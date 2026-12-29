// Zentrale für die Bilal-Uhren.
//   POST /api/hello            Uhr meldet sich (alle 10 Minuten); Antwort {"update":true}, wenn sie aktualisieren soll
//   GET  /                     Übersichtsseite (Passwort = Geheimnis ADMIN_PASSWORD)
//   GET  /admin/api/clocks     Liste der Uhren          ┐
//   POST /admin/api/update     {"ids":[…]} oder {"all":true}  ├ nur mit Authorization: Bearer <Passwort>
//   POST /admin/api/forget     {"id":"…"}               │
//   GET  /admin/api/interest   Interessenten-Liste       │
//   POST /admin/api/interest/delete {"email":"…"}        ┘
//   /admin/api/library…        Azan-Bibliothek pflegen (src/library.js), ebenfalls nur mit Passwort
//   POST /api/interest         Produktseite: {"email","lang"} (nur von der Produktseite, gedrosselt)
//   POST /api/contact          Produktseite: {"name","email","phone","message","lang"} (gedrosselt)
//   Beide schicken dir eine Benachrichtigung und dem Kunden eine Bestätigung (src/mail.js, Einrichtung siehe README.md)
//   GET  /admin/api/requests   Anfragen, dazu …/requests/delete, /admin/api/offer/preview und /admin/api/offer/send (Antwort mit Preis)
import PAGE from './page.html';
import LAME from './vendor/lame.min.txt';
import { library, submit } from './library.js';
import { thanksMail, ownerMail, deliver, mailLang } from './mail.js';
import { contactTable, requests, orderApi, autoOffer } from './orders.js';
import ORDER from './order.html';
import DEDICATION from './widmung.txt';
import MAPJS from './vendor/maplibre-gl.txt';
import MAPCSS from './vendor/maplibre-gl.css.txt';
import OLKARTE from './vendor/ol-karte.txt'; // OpenLayers, BSD-2-Clause, gebaut aus ../karte/karte.js

const MANIFEST = 'https://faresbadawi.github.io/adhan-wecker/ota/manifest.json';
export const json = (data, status = 200) => new Response(JSON.stringify(data), {
  status, headers: { 'content-type': 'application/json; charset=utf-8', 'cache-control': 'no-store' },
});
export const now = () => Math.floor(Date.now() / 1000);
export const clip = (v, n) => String(v ?? '').slice(0, n);

export async function sha256(text) {
  const d = await crypto.subtle.digest('SHA-256', new TextEncoder().encode(text));
  return [...new Uint8Array(d)].map(b => b.toString(16).padStart(2, '0')).join('');
}

// Passwort vergleichen, ohne durch die Laufzeit etwas zu verraten
async function authorized(req, env) {
  const got = (req.headers.get('authorization') || '').replace(/^Bearer /, '');
  if (!env.ADMIN_PASSWORD || !got) return false;
  const [a, b] = await Promise.all([sha256(got), sha256(env.ADMIN_PASSWORD)]);
  let diff = 0;
  for (let i = 0; i < a.length; i++) diff |= a.charCodeAt(i) ^ b.charCodeAt(i);
  return diff === 0;
}

async function hello(req, env) {
  let b;
  try { b = await req.json(); } catch { return json({ error: 'json' }, 400); }
  if (!/^[0-9a-f]{12}$/.test(b.id || '') || !/^[0-9a-f]{32}$/.test(b.secret || '')) return json({ error: 'id' }, 400);
  const hash = await sha256(b.secret);
  const row = await env.DB.prepare('SELECT secret_hash, update_wanted FROM clocks WHERE id = ?').bind(b.id).first();
  if (row && row.secret_hash !== hash) return json({ error: 'secret' }, 403);
  const t = now();
  const vals = [clip(b.name, 40), clip(b.city, 60), clip(b.country, 8), clip(b.version, 16), b.build | 0,
    Number.isFinite(b.rssi) ? b.rssi | 0 : null, Number.isFinite(b.uptime) ? b.uptime | 0 : null, t];
  if (!row) {
    await env.DB.prepare(`INSERT INTO clocks (name, city, country, version, build, rssi, uptime, last_seen, id, secret_hash, first_seen)
      VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)`).bind(...vals, b.id, hash, t).run();
    return json({ update: false });
  }
  // Update-Wunsch wird mit dieser Antwort zugestellt und dann gelöscht
  await env.DB.prepare(`UPDATE clocks SET name = ?, city = ?, country = ?, version = ?, build = ?, rssi = ?, uptime = ?,
    last_seen = ?, update_wanted = 0 WHERE id = ?`).bind(...vals, b.id).run();
  return json({ update: row.update_wanted === 1 });
}

// Produktseite: E-Mail für die Interessenten-Liste. Nur von den eigenen Seiten, höchstens 5 je Stunde und Adresse.
const ORIGINS = ['https://faresbadawi.github.io'];
const cors = req => {
  const o = req.headers.get('origin') || '';
  const ok = ORIGINS.includes(o) || /^http:\/\/(localhost|127\.0\.0\.1|192\.168\.\d+\.\d+)(:\d+)?$/.test(o);
  return ok ? { 'access-control-allow-origin': o, 'access-control-allow-methods': 'POST', 'access-control-allow-headers': 'content-type', vary: 'origin' } : null;
};
async function interest(req, env, ctx) {
  const h = cors(req);
  if (!h) return json({ error: 'origin' }, 403);
  const reply = (data, status = 200) => { const r = json(data, status); for (const [k, v] of Object.entries(h)) r.headers.set(k, v); return r; };
  if (req.method === 'OPTIONS') return reply({});
  let b;
  try { b = await req.json(); } catch { return reply({ error: 'json' }, 400); }
  if (b.website) return reply({ ok: true }); // Falle für Bots: verstecktes Feld ausgefüllt
  const email = String(b.email || '').trim().toLowerCase();
  if (email.length > 120 || !/^[^\s@]+@[^\s@]+\.[^\s@]{2,}$/.test(email)) return reply({ error: 'email' }, 400);
  const ipHash = (await sha256('bilal:' + (req.headers.get('cf-connecting-ip') || ''))).slice(0, 16);
  const t = now();
  const recent = await env.DB.prepare('SELECT COUNT(*) AS n FROM interest WHERE ip_hash = ? AND created > ?').bind(ipHash, t - 3600).first();
  if (recent && recent.n >= 5) return reply({ error: 'later' }, 429);
  const fresh = await env.DB.prepare('INSERT OR IGNORE INTO interest (email, lang, created, ip_hash) VALUES (?, ?, ?, ?)')
    .bind(email, clip(b.lang, 4), t, ipHash).run();
  if (fresh.meta && fresh.meta.changes) ctx.waitUntil(Promise.all([
    deliver(env, { to: env.OWNER_EMAIL, replyTo: email, ...ownerMail({ name: '', email, phone: '', message: '', lang: mailLang(b.lang) }, new URL(req.url).origin + '/') }),
    deliver(env, { to: email, replyTo: env.OWNER_EMAIL, ...thanksMail(mailLang(b.lang), '') }),
  ]));
  return reply({ ok: true });
}

async function contact(req, env, ctx) {
  const h = cors(req);
  if (!h) return json({ error: 'origin' }, 403);
  const reply = (data, status = 200) => { const r = json(data, status); for (const [k, v] of Object.entries(h)) r.headers.set(k, v); return r; };
  if (req.method === 'OPTIONS') return reply({});
  let b;
  try { b = await req.json(); } catch { return reply({ error: 'json' }, 400); }
  if (b.website) return reply({ ok: true });
  const email = String(b.email || '').trim().toLowerCase();
  const phone = clip(b.phone, 40).trim(), name = clip(b.name, 80).trim(), message = clip(b.message, 2000).trim();
  if (email && (email.length > 120 || !/^[^\s@]+@[^\s@]+\.[^\s@]{2,}$/.test(email))) return reply({ error: 'email' }, 400);
  if (!email) return reply({ error: 'email' }, 400);
  await contactTable(env);
  const ipHash = (await sha256('bilal:' + (req.headers.get('cf-connecting-ip') || ''))).slice(0, 16);
  const t = now();
  const recent = await env.DB.prepare('SELECT COUNT(*) AS n FROM contact WHERE ip_hash = ? AND created > ?').bind(ipHash, t - 3600).first();
  if (recent && recent.n >= 5) return reply({ error: 'later' }, 429);
  const lang = mailLang(b.lang);
  const ins = await env.DB.prepare('INSERT INTO contact (name, email, phone, message, lang, created, ip_hash) VALUES (?, ?, ?, ?, ?, ?, ?)')
    .bind(name, email, phone, message, lang, t, ipHash).run();
  const id = ins.meta.last_row_id;
  // E-Mails nach der Antwort verschicken, der Besucher muss nicht darauf warten
  ctx.waitUntil((async () => {
    const origin = new URL(req.url).origin, { sent, ...antwort } = await autoOffer(env, { id, name, lang, token: '' }, origin);
    const err = await deliver(env, { to: email, replyTo: env.OWNER_EMAIL, ...antwort });
    await deliver(env, { to: env.OWNER_EMAIL, replyTo: email, ...ownerMail({ name, email, phone, message, lang }, origin + '/#anfrage=' + id, !err && !!sent) });
    if (!err && sent) await sent();
    await env.DB.prepare('UPDATE contact SET mail = ? WHERE id = ?').bind(err || 'ok', id).run();
  })());
  return reply({ ok: true });
}

async function latest() {
  try {
    const r = await fetch(MANIFEST, { cf: { cacheTtl: 120 } });
    const m = await r.json();
    return { build: m.build | 0, version: m.version || '' };
  } catch { return { build: 0, version: '' }; }
}

async function clockTable(env) {
  const have = new Set((await env.DB.prepare('PRAGMA table_info(clocks)').all()).results.map(c => c.name));
  for (const c of ['color', 'note', 'place']) if (!have.has(c)) await env.DB.prepare(`ALTER TABLE clocks ADD COLUMN ${c} TEXT NOT NULL DEFAULT ''`).run();
  await env.DB.prepare('CREATE TABLE IF NOT EXISTS places (key TEXT PRIMARY KEY, lat REAL, lon REAL, checked INTEGER NOT NULL)').run();
}
// Stadtmitte zu jeder Uhr für die Karte. Gesucht wird nur der Stadtname (Open-Meteo), einmal je Stadt.
async function placed(env, clocks) {
  // Selbst eingetragener Ort geht vor: Die Uhr meldet nur, was in der App eingestellt ist (ab Werk Braunschweig)
  clocks = clocks.map(c => ({ ...c, said: c.city, ...(c.place ? { city: c.place, country: '' } : {}) }));
  const key = c => `${(c.country || '').toUpperCase()}|${(c.city || '').trim().toLowerCase()}`, t = now();
  const known = new Map((await env.DB.prepare('SELECT key, lat, lon, checked FROM places').all()).results.map(r => [r.key, r]));
  const need = new Map(clocks.filter(c => c.city).map(c => [key(c), c]).filter(([k]) => { const r = known.get(k); return !r || (r.lat === null && t - r.checked > 86400); }));
  await Promise.all([...need].slice(0, 10).map(async ([k, c]) => {
    let hit = null;
    try {
      const u = new URL('https://geocoding-api.open-meteo.com/v1/search');
      u.searchParams.set('name', c.city); u.searchParams.set('count', '10');
      const r = await fetch(u, { signal: AbortSignal.timeout(5000) });
      if (!r.ok) return;
      const list = (await r.json()).results || [];
      hit = list.find(x => !c.country || x.country_code === c.country.toUpperCase()) || null;
    } catch { return; }
    const row = { key: k, lat: hit ? hit.latitude : null, lon: hit ? hit.longitude : null, checked: t };
    known.set(k, row);
    await env.DB.prepare('INSERT OR REPLACE INTO places (key, lat, lon, checked) VALUES (?, ?, ?, ?)').bind(row.key, row.lat, row.lon, t).run();
  }));
  return clocks.map(c => { const r = known.get(key(c)); return { ...c, lat: r ? r.lat : null, lon: r ? r.lon : null }; });
}

async function admin(req, env, path) {
  if (!await authorized(req, env)) return json({ error: 'login' }, 401);
  if (path === '/admin/api/library' || path.startsWith('/admin/api/library/')) return library(req, env, path);
  if (path === '/admin/api/clocks' && req.method === 'GET') {
    await clockTable(env);
    const [{ results }, l] = await Promise.all([
      env.DB.prepare('SELECT id, name, city, country, version, build, rssi, uptime, first_seen, last_seen, update_wanted, color, note, place FROM clocks ORDER BY name COLLATE NOCASE').all(),
      latest(),
    ]);
    return json({ now: now(), latest: l, clocks: await placed(env, results) });
  }
  if (path === '/admin/api/interest' && req.method === 'GET') {
    const { results } = await env.DB.prepare('SELECT email, lang, created FROM interest ORDER BY created DESC').all();
    return json({ interest: results });
  }
  if (path.startsWith('/admin/api/requests') || path.startsWith('/admin/api/offer/')) return requests(req, env, path);
  if (req.method !== 'POST') return json({ error: 'method' }, 405);
  const b = await req.json().catch(() => ({}));
  if (path === '/admin/api/interest/delete') {
    await env.DB.prepare('DELETE FROM interest WHERE email = ?').bind(String(b.email || '')).run();
    return json({ ok: true });
  }
  if (path === '/admin/api/update') {
    if (b.all) await env.DB.prepare('UPDATE clocks SET update_wanted = 1').run();
    else for (const id of (b.ids || []).slice(0, 200)) await env.DB.prepare('UPDATE clocks SET update_wanted = 1 WHERE id = ?').bind(String(id)).run();
    return json({ ok: true });
  }
  if (path === '/admin/api/clock') { // Farbe und Notiz trägst du selbst ein, die Uhr kennt beides nicht
    await clockTable(env);
    await env.DB.prepare('UPDATE clocks SET color = ?, note = ?, place = ? WHERE id = ?').bind(['schwarz', 'weiss'].includes(b.color) ? b.color : '', clip(b.note, 200).trim(), clip(b.place, 60).trim(), String(b.id || '')).run();
    return json({ ok: true });
  }
  if (path === '/admin/api/forget') {
    await env.DB.prepare('DELETE FROM clocks WHERE id = ?').bind(String(b.id || '')).run();
    return json({ ok: true });
  }
  return json({ error: 'not found' }, 404);
}

// Widmung zeichnen (Bestellseite und Zentrale) und Karte (MapLibre und OpenLayers, BSD-Lizenz, src/vendor/)
const FILES = { '/widmung.js': [DEDICATION, 'text/javascript', 300], '/maplibre.js': [MAPJS, 'text/javascript', 86400], '/maplibre.css': [MAPCSS, 'text/css', 86400], '/karte.js': [OLKARTE, 'text/javascript', 86400] };

export default {
  async fetch(req, env, ctx) {
    const { pathname } = new URL(req.url);
    if (pathname === '/api/hello' && req.method === 'POST') return hello(req, env);
    if (pathname === '/api/interest' && (req.method === 'POST' || req.method === 'OPTIONS')) return interest(req, env, ctx);
    if (pathname === '/api/contact' && (req.method === 'POST' || req.method === 'OPTIONS')) return contact(req, env, ctx);
    if (pathname === '/api/submit' && (req.method === 'POST' || req.method === 'OPTIONS')) return submit(req, env); // Azan aus der App einsenden
    if (pathname.startsWith('/admin/api/')) return admin(req, env, pathname);
    if (pathname.startsWith('/api/order/')) return orderApi(req, env, ctx, pathname.slice(11));
    if (pathname === '/bestellen' || /^\/bestellung\/[0-9a-f]{32}$/.test(pathname)) return new Response(ORDER, { headers: {
      'content-type': 'text/html; charset=utf-8', 'cache-control': 'no-store', 'x-robots-tag': 'noindex', 'x-frame-options': 'DENY', 'referrer-policy': 'no-referrer',
      'content-security-policy': "default-src 'none'; script-src 'self' 'unsafe-inline'; style-src 'unsafe-inline'; connect-src 'self'; font-src https://faresbadawi.github.io; img-src 'self' data: https://faresbadawi.github.io; form-action 'none'; base-uri 'none'",
    } });
    if (FILES[pathname]) return new Response(FILES[pathname][0], { headers: { 'content-type': FILES[pathname][1] + '; charset=utf-8', 'cache-control': 'public, max-age=' + FILES[pathname][2] } });
    // MP3-Encoder für das Komprimieren im Browser (lamejs, LGPL, src/vendor/)
    if (pathname === '/lame.js') return new Response(LAME, { headers: { 'content-type': 'text/javascript; charset=utf-8', 'cache-control': 'public, max-age=86400' } });
    if (pathname === '/' || pathname === '/index.html') {
      return new Response(PAGE, { headers: {
        'content-type': 'text/html; charset=utf-8', 'cache-control': 'no-store',
        'content-security-policy': "default-src 'self'; frame-src 'self' https://faresbadawi.github.io; style-src 'self' 'unsafe-inline' https://fonts.googleapis.com; font-src https://fonts.gstatic.com https://faresbadawi.github.io; worker-src blob:; script-src 'self' 'unsafe-inline'; connect-src 'self' https://faresbadawi.github.io https://tiles.openfreemap.org; media-src 'self' blob: https://faresbadawi.github.io; img-src 'self' data: blob: https://faresbadawi.github.io https://tiles.openfreemap.org",
        'x-frame-options': 'DENY', 'referrer-policy': 'no-referrer',
      } });
    }
    return new Response('Nicht gefunden', { status: 404 });
  },
};
