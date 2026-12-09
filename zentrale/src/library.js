// Azan-Bibliothek in der Zentrale pflegen. Die Dateien liegen weiter auf GitHub Pages (Zweig gh-pages, Ordner azans/):
//   library.json + library.sig   was Uhr und App lesen (unterschrieben, die Uhr prüft mit include/library_pubkey.h)
//   voices.json                  Angaben nur für die Zentrale: Namen, Land, Quelle, Lizenz
//   <id>.mp3, <id>_fajr.mp3      die Stimmen (schon im Browser komprimiert)
// Jede Änderung ist ein Commit auf gh-pages; GitHub Pages veröffentlicht ihn nach etwa einer Minute.
//
//   GET  /admin/api/library          Liste mit allen Angaben
//   POST /admin/api/library/blob     Rumpf {"content":"<base64>","encoding":"base64"} → {"sha"} (Datei zu GitHub)
//   POST /admin/api/library/save     {"voice":{id,name,country,source,license},"files":{"n":{blob,size,sha,dur},"f":… oder null},"isNew"}
//   POST /admin/api/library/delete   {"id"}
//   POST /admin/api/library/order    {"ids":[…]}
//
// Geheimnisse (npx wrangler secret put …): GITHUB_TOKEN (Schreibrecht auf das Repository),
// LIBRARY_KEY (Inhalt von ~/.config/azan-wecker/library-key.pem).

const REPO = 'faresbadawi/adhan-wecker';
const BRANCH = 'gh-pages';
const DIR = 'azans';
export const LIB_URL = 'https://faresbadawi.github.io/adhan-wecker/azans/';
const ID_RE = /^[a-z0-9_]{1,24}$/;
const RESERVED = ['custom', 'ramadan', 'upload'];
const MAX_FILE = 6 * 1024 * 1024; // eine Stimme hat komprimiert meist unter 1,5 MB

const json = (data, status = 200) => new Response(JSON.stringify(data), {
  status, headers: { 'content-type': 'application/json; charset=utf-8', 'cache-control': 'no-store' },
});
const clip = (v, n) => String(v ?? '').trim().slice(0, n);

// ---------- GitHub
function gh(env) {
  const api = (env.GITHUB_API || 'https://api.github.com') + '/repos/' + (env.GITHUB_REPO || REPO);
  const headers = {
    authorization: 'Bearer ' + env.GITHUB_TOKEN, 'user-agent': 'bilal-zentrale',
    accept: 'application/vnd.github+json', 'x-github-api-version': '2022-11-28',
  };
  async function call(method, path, body, raw) {
    const r = await fetch(api + path, {
      method, body: body === undefined ? undefined : (raw ? body : JSON.stringify(body)),
      headers: { ...headers, ...(body !== undefined ? { 'content-type': 'application/json' } : {}) },
    });
    if (!r.ok) {
      const e = new Error('GitHub ' + r.status + ' ' + method + ' ' + path + ': ' + (await r.text()).slice(0, 200));
      e.status = r.status;
      throw e;
    }
    return r.json();
  }
  async function file(ref, path) {
    const r = await fetch(api + '/contents/' + path + '?ref=' + ref, { headers: { ...headers, accept: 'application/vnd.github.raw+json' } });
    if (r.status === 404) return null;
    if (!r.ok) throw new Error('GitHub ' + r.status + ' ' + path);
    return r.text();
  }
  return { call, file };
}

// Aktuellen Stand lesen: Angaben (voices.json) und Liste der Uhren (library.json), beide in derselben Reihenfolge
async function readState(env) {
  const g = gh(env);
  const ref = await g.call('GET', '/git/ref/heads/' + BRANCH);
  const head = ref.object.sha;
  const [metaTxt, libTxt] = await Promise.all([g.file(head, DIR + '/voices.json'), g.file(head, DIR + '/library.json')]);
  const lib = libTxt ? JSON.parse(libTxt) : { v: 1, voices: [] };
  const files = Object.fromEntries((lib.voices || []).map(v => [v.id, v.files]));
  let meta = metaTxt ? JSON.parse(metaTxt) : [];
  // Stimmen, die nur in library.json stehen, nicht verlieren
  for (const v of lib.voices || []) if (!meta.find(m => m.id === v.id)) meta.push({ id: v.id, name: v.name, country: v.country });
  meta = meta.filter(m => files[m.id]);
  return { g, head, meta, files };
}

// Neuen Stand als einen Commit schreiben. changes: weitere Dateien {path: blobSha|null}
async function writeState(env, st, message, changes = {}) {
  const lib = {
    v: 1,
    voices: st.meta.map(m => {
      const e = { id: m.id, name: m.name, files: st.files[m.id] };
      if (m.country) e.country = m.country;
      if (m.place) e.place = m.place; // Moschee/Stadt, für die Anzeige in der App
      if (m.h) e.h = 1; // Haramain (Mekka, Medina): eigener Filter in der App
      return e;
    }),
  };
  const libTxt = JSON.stringify(lib);
  const sig = await sign(env, libTxt);
  const tree = [
    { path: DIR + '/library.json', mode: '100644', type: 'blob', content: libTxt },
    { path: DIR + '/library.sig', mode: '100644', type: 'blob', content: sig + '\n' },
    { path: DIR + '/voices.json', mode: '100644', type: 'blob', content: JSON.stringify(st.meta, null, 2) + '\n' },
    ...Object.entries(changes).map(([path, sha]) => ({ path: DIR + '/' + path, mode: '100644', type: 'blob', sha })),
  ];
  const base = await st.g.call('GET', '/git/commits/' + st.head);
  const t = await st.g.call('POST', '/git/trees', { base_tree: base.tree.sha, tree });
  const c = await st.g.call('POST', '/git/commits', { message: 'Azan-Bibliothek: ' + message, tree: t.sha, parents: [st.head] });
  await st.g.call('PATCH', '/git/refs/heads/' + BRANCH, { sha: c.sha, force: false });
  return lib.voices.length;
}

// Ändern mit einem zweiten Versuch, falls gleichzeitig jemand anderes (z. B. tools/publish.sh) auf gh-pages geschrieben hat
async function change(env, fn) {
  for (let i = 0; ; i++) {
    const st = await readState(env);
    const res = fn(st);
    if (res.error) return json({ error: res.error }, 400);
    try {
      const n = await writeState(env, st, res.message, res.changes);
      return json({ ok: true, count: n });
    } catch (e) {
      if (i === 0 && (e.status === 422 || e.status === 409)) continue;
      throw e;
    }
  }
}

// ---------- Unterschrift (ECDSA P-256 mit SHA-256, DER als Hex – wie openssl dgst -sha256 -sign)
const b64bytes = s => Uint8Array.from(atob(s), c => c.charCodeAt(0));
const cat = (...a) => { const o = new Uint8Array(a.reduce((n, x) => n + x.length, 0)); let p = 0; for (const x of a) { o.set(x, p); p += x.length; } return o; };
function der(tag, body) {
  const n = body.length;
  const len = n < 128 ? [n] : n < 256 ? [0x81, n] : [0x82, n >> 8, n & 255];
  return cat(new Uint8Array([tag, ...len]), body);
}
// "EC PRIVATE KEY" (SEC1, so erzeugt openssl ecparam) in PKCS#8 einpacken – nur das kann WebCrypto lesen
function pkcs8(pem) {
  const body = b64bytes(pem.replace(/-----[^-]+-----|\s/g, ''));
  if (!/BEGIN EC PRIVATE KEY/.test(pem)) return body;
  const algo = der(0x30, cat(
    der(0x06, new Uint8Array([0x2a, 0x86, 0x48, 0xce, 0x3d, 0x02, 0x01])), // ecPublicKey
    der(0x06, new Uint8Array([0x2a, 0x86, 0x48, 0xce, 0x3d, 0x03, 0x01, 0x07])), // prime256v1
  ));
  return der(0x30, cat(new Uint8Array([0x02, 0x01, 0x00]), algo, der(0x04, body)));
}
function derInt(b) {
  let i = 0;
  while (i < b.length - 1 && b[i] === 0) i++;
  b = b.slice(i);
  return der(0x02, b[0] & 0x80 ? cat(new Uint8Array([0]), b) : b);
}
let keyCache = null;
async function sign(env, text) {
  if (!env.LIBRARY_KEY) throw new Error('LIBRARY_KEY fehlt');
  keyCache = keyCache || await crypto.subtle.importKey('pkcs8', pkcs8(env.LIBRARY_KEY), { name: 'ECDSA', namedCurve: 'P-256' }, false, ['sign']);
  const raw = new Uint8Array(await crypto.subtle.sign({ name: 'ECDSA', hash: 'SHA-256' }, keyCache, new TextEncoder().encode(text)));
  const sig = der(0x30, cat(derInt(raw.slice(0, 32)), derInt(raw.slice(32))));
  return [...sig].map(b => b.toString(16).padStart(2, '0')).join('');
}

// ---------- Prüfen der Eingaben
function cleanVoice(v) {
  const name = {};
  for (const k of ['ar', 'de', 'en', 'tr']) { const s = clip(v && v.name && v.name[k], 80); if (s) name[k] = s; }
  if (!name.ar || !name.en) return { error: 'Name auf Arabisch und Englisch nötig' };
  for (const k of ['de', 'tr']) if (name[k] === name.en) delete name[k]; // die App nimmt dann Englisch – spart Platz
  const m = { id: String(v.id || ''), name };
  const place = {};
  for (const k of ['ar', 'de', 'en']) { const s = clip(v && v.place && v.place[k], 80); if (s) place[k] = s; }
  if (place.de === place.en) delete place.de;
  if (Object.keys(place).length) m.place = place;
  if (v.h) m.h = 1;
  const country = clip(v.country, 2).toUpperCase();
  if (country && !/^[A-Z]{2}$/.test(country)) return { error: 'Land: zwei Buchstaben, z. B. EG' };
  if (country) m.country = country;
  const source = clip(v.source, 300), license = clip(v.license, 120);
  if (source) m.source = source;
  if (license) m.license = license;
  return { m };
}
function cleanFile(f) {
  if (!f || !/^[0-9a-f]{40}$/.test(f.blob || '') || !/^[0-9a-f]{64}$/.test(f.sha || '')) return null;
  const size = f.size | 0, dur = Math.round(Number(f.dur) || 0);
  if (size < 1000 || size > MAX_FILE || dur < 5 || dur > 900) return null;
  return { blob: f.blob, info: [size, f.sha, dur] };
}

// ---------- Anfragen
export async function library(req, env, path) {
  if (path.startsWith('/admin/api/library/submission')) return submissions(req, env, path); // geht auch ohne GitHub
  if (!env.GITHUB_TOKEN || !env.LIBRARY_KEY) {
    // Noch nicht eingerichtet: nur anzeigen, was online steht
    if (path === '/admin/api/library' && req.method === 'GET') {
      const [lib, meta] = await Promise.all([
        fetch(LIB_URL + 'library.json', { cf: { cacheTtl: 0 } }).then(r => r.json()).catch(() => ({ voices: [] })),
        fetch(LIB_URL + 'voices.json', { cf: { cacheTtl: 0 } }).then(r => r.json()).catch(() => []),
      ]);
      return json({ base: LIB_URL, ready: false, voices: (lib.voices || []).map(v => ({ ...(meta.find(m => m.id === v.id) || {}), ...v })) });
    }
    return json({ error: 'Zentrale nicht eingerichtet: GITHUB_TOKEN und LIBRARY_KEY fehlen' }, 503);
  }
  try {
    if (path === '/admin/api/library' && req.method === 'GET') {
      const st = await readState(env);
      return json({ base: LIB_URL, ready: true, voices: st.meta.map(m => ({ ...m, files: st.files[m.id] })) });
    }
    if (req.method !== 'POST') return json({ error: 'method' }, 405);

    if (path === '/admin/api/library/blob') {
      // Rumpf unverändert an GitHub weiterreichen (spart Rechenzeit im Worker)
      const len = Number(req.headers.get('content-length') || 0);
      if (!len || len > MAX_FILE * 1.4 + 100) return json({ error: 'Datei zu groß' }, 413);
      const out = await gh(env).call('POST', '/git/blobs', await req.arrayBuffer(), true);
      return json({ sha: out.sha });
    }

    const b = await req.json().catch(() => ({}));
    if (path === '/admin/api/library/save') {
      const c = cleanVoice(b.voice || {});
      if (c.error) return json({ error: c.error }, 400);
      const m = c.m;
      if (!ID_RE.test(m.id) || RESERVED.includes(m.id)) return json({ error: 'Kennung: nur a–z, 0–9 und _, höchstens 24 Zeichen' }, 400);
      const files = b.files || {};
      const n = files.n ? cleanFile(files.n) : null, f = files.f ? cleanFile(files.f) : null;
      if ((files.n && !n) || (files.f && !f)) return json({ error: 'Datei ungültig' }, 400);
      return change(env, st => {
        const i = st.meta.findIndex(x => x.id === m.id);
        if (b.isNew && i >= 0) return { error: 'Diese Kennung gibt es schon' };
        if (!b.isNew && i < 0) return { error: 'Stimme nicht gefunden' };
        if (i < 0 && !n) return { error: 'Azan-Datei fehlt' };
        const changes = {};
        const fl = { ...(st.files[m.id] || {}) };
        if (n) { fl.n = n.info; changes[m.id + '.mp3'] = n.blob; }
        if (f) { fl.f = f.info; changes[m.id + '_fajr.mp3'] = f.blob; }
        if (files.f === null && fl.f) { delete fl.f; changes[m.id + '_fajr.mp3'] = null; }
        st.files[m.id] = fl;
        if (i < 0) st.meta.push(m); else st.meta[i] = m;
        return { message: (i < 0 ? 'neu ' : '') + m.id, changes };
      });
    }
    if (path === '/admin/api/library/delete') {
      const id = String(b.id || '');
      return change(env, st => {
        const fl = st.files[id];
        if (!fl) return { error: 'Stimme nicht gefunden' };
        st.meta = st.meta.filter(x => x.id !== id);
        delete st.files[id];
        const changes = { [id + '.mp3']: null };
        if (fl.f) changes[id + '_fajr.mp3'] = null;
        return { message: id + ' gelöscht', changes };
      });
    }
    if (path === '/admin/api/library/order') {
      const ids = (b.ids || []).map(String);
      return change(env, st => {
        if (ids.length !== st.meta.length || !st.meta.every(m => ids.includes(m.id))) return { error: 'Liste hat sich geändert, bitte neu laden' };
        st.meta.sort((a, c) => ids.indexOf(a.id) - ids.indexOf(c.id));
        return { message: 'Reihenfolge', changes: {} };
      });
    }
    return json({ error: 'not found' }, 404);
  } catch (e) {
    console.log('Bibliothek', String(e));
    return json({ error: String(e.message || e).slice(0, 200) }, 502);
  }
}

// ---------- Einsendungen aus der App: Nutzer schicken einen (schon komprimierten) Azan, du prüfst ihn in der Zentrale.
//   POST /api/submit                                  FormData: meta (JSON), n (MP3), f (MP3, freiwillig) – öffentlich, gedrosselt
//   GET  /admin/api/library/submissions               Liste
//   GET  /admin/api/library/submission/<id>/<n|f>     die MP3
//   POST /admin/api/library/submission/delete {"id"}  löschen (auch nach dem Annehmen)
const SUB_MAX = 1900000; // D1: höchstens 2 MB je Zeile
const SUB_ORIGINS = /^(https:\/\/faresbadawi\.github\.io|https:\/\/bilal\.app|http:\/\/(localhost|127\.0\.0\.1|192\.168\.\d+\.\d+|10\.\d+\.\d+\.\d+|172\.(1[6-9]|2\d|3[01])\.\d+\.\d+|[a-z0-9-]+\.local)(:\d+)?)$/;
async function subTables(env) {
  await env.DB.batch([
    env.DB.prepare('CREATE TABLE IF NOT EXISTS submissions (id INTEGER PRIMARY KEY AUTOINCREMENT, created INTEGER, meta TEXT, ip_hash TEXT)'),
    env.DB.prepare('CREATE TABLE IF NOT EXISTS submission_files (sub_id INTEGER, slot TEXT, data BLOB, PRIMARY KEY (sub_id, slot))'),
  ]);
}
const isMp3 = b => b.length > 1000 && ((b[0] === 0x49 && b[1] === 0x44 && b[2] === 0x33) || (b[0] === 0xff && (b[1] & 0xe0) === 0xe0));

export async function submit(req, env) {
  const origin = req.headers.get('origin') || '';
  const h = SUB_ORIGINS.test(origin) ? { 'access-control-allow-origin': origin, 'access-control-allow-methods': 'POST', vary: 'origin' } : {};
  const reply = (data, status = 200) => { const r = json(data, status); for (const [k, v] of Object.entries(h)) r.headers.set(k, v); return r; };
  if (req.method === 'OPTIONS') return reply({});
  if (origin && !h['access-control-allow-origin']) return reply({ error: 'origin' }, 403);
  if (Number(req.headers.get('content-length') || 0) > 2 * SUB_MAX + 20000) return reply({ error: 'zu groß' }, 413);
  let fd;
  try { fd = await req.formData(); } catch { return reply({ error: 'form' }, 400); }
  let m;
  try { m = JSON.parse(fd.get('meta') || '{}'); } catch { return reply({ error: 'meta' }, 400); }
  const meta = { ar: clip(m.ar, 80), en: clip(m.en, 80), place: clip(m.place, 80), country: clip(m.country, 40), contact: clip(m.contact, 120), note: clip(m.note, 500), lang: clip(m.lang, 4) };
  if (!meta.ar) return reply({ error: 'name' }, 400);
  const files = {};
  for (const slot of ['n', 'f']) {
    const f = fd.get(slot);
    if (!f || typeof f === 'string') continue;
    const b = new Uint8Array(await f.arrayBuffer());
    if (b.length > SUB_MAX || !isMp3(b)) return reply({ error: 'datei' }, 400);
    files[slot] = b;
  }
  if (!files.n) return reply({ error: 'datei' }, 400);
  await subTables(env);
  const ipHash = (await sha256hex('bilal:' + (req.headers.get('cf-connecting-ip') || ''))).slice(0, 16);
  const t = Math.floor(Date.now() / 1000);
  const recent = await env.DB.prepare('SELECT COUNT(*) AS n FROM submissions WHERE ip_hash = ? AND created > ?').bind(ipHash, t - 3600).first();
  if (recent && recent.n >= 5) return reply({ error: 'später' }, 429);
  const row = await env.DB.prepare('INSERT INTO submissions (created, meta, ip_hash) VALUES (?, ?, ?) RETURNING id').bind(t, JSON.stringify(meta), ipHash).first();
  for (const [slot, b] of Object.entries(files))
    await env.DB.prepare('INSERT INTO submission_files (sub_id, slot, data) VALUES (?, ?, ?)').bind(row.id, slot, b).run();
  await mailOwner(env, 'Bilal: neuer Azan eingesendet – ' + (meta.en || meta.ar),
    `Name: ${meta.ar}${meta.en ? ' / ' + meta.en : ''}\nOrt: ${[meta.place, meta.country].filter(Boolean).join(', ')}\nFajr-Fassung: ${files.f ? 'ja' : 'nein'}\nVon: ${meta.contact || '–'}\nHinweis: ${meta.note || '–'}\n\nPrüfen in der Zentrale unter „Azan-Bibliothek“.`);
  return reply({ ok: true });
}
async function sha256hex(text) {
  const d = await crypto.subtle.digest('SHA-256', new TextEncoder().encode(text));
  return [...new Uint8Array(d)].map(b => b.toString(16).padStart(2, '0')).join('');
}
async function mailOwner(env, subject, text) {
  if (!env.RESEND_API_KEY || !env.OWNER_EMAIL) return;
  try {
    const r = await fetch('https://api.resend.com/emails', {
      method: 'POST', headers: { authorization: 'Bearer ' + env.RESEND_API_KEY, 'content-type': 'application/json' },
      body: JSON.stringify({ from: env.MAIL_FROM || 'Bilal <onboarding@resend.dev>', to: [env.OWNER_EMAIL], subject, text }),
    });
    if (!r.ok) console.log('Resend', r.status, (await r.text()).slice(0, 200));
  } catch (e) { console.log('Resend Fehler', String(e)); }
}

export async function submissions(req, env, path) {
  await subTables(env);
  if (path === '/admin/api/library/submissions' && req.method === 'GET') {
    const { results } = await env.DB.prepare(`SELECT s.id, s.created, s.meta, GROUP_CONCAT(f.slot || ':' || LENGTH(f.data)) AS files
      FROM submissions s LEFT JOIN submission_files f ON f.sub_id = s.id GROUP BY s.id ORDER BY s.created DESC`).all();
    return json({ submissions: results.map(r => ({ id: r.id, created: r.created, meta: JSON.parse(r.meta || '{}'),
      files: Object.fromEntries(String(r.files || '').split(',').filter(Boolean).map(x => { const [k, n] = x.split(':'); return [k, Number(n)]; })) })) });
  }
  const m = path.match(/^\/admin\/api\/library\/submission\/(\d+)\/([nf])$/);
  if (m && req.method === 'GET') {
    const r = await env.DB.prepare('SELECT data FROM submission_files WHERE sub_id = ? AND slot = ?').bind(Number(m[1]), m[2]).first();
    if (!r) return json({ error: 'not found' }, 404);
    return new Response(new Uint8Array(r.data), { headers: { 'content-type': 'audio/mpeg', 'cache-control': 'no-store' } });
  }
  if (path === '/admin/api/library/submission/delete' && req.method === 'POST') {
    const b = await req.json().catch(() => ({}));
    const id = Number(b.id) || 0;
    await env.DB.batch([env.DB.prepare('DELETE FROM submission_files WHERE sub_id = ?').bind(id), env.DB.prepare('DELETE FROM submissions WHERE id = ?').bind(id)]);
    return json({ ok: true });
  }
  return json({ error: 'not found' }, 404);
}
