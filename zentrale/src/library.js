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
  if (!name.ar || !name.de || !name.en) return { error: 'Name auf Arabisch, Deutsch und Englisch nötig' };
  if (!name.tr) name.tr = name.en;
  const m = { id: String(v.id || ''), name };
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
