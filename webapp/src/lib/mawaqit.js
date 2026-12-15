// Mawaqit auf dem Handy (nur Android-App, der Browser allein darf mawaqit.net nicht abfragen) – wie auf der Uhr:
//  1. mit Konto: offizielle Schnittstelle /api/2.0/mosque/<uuid>/prayer-times (ganzes Jahr + Angaben zur Moschee)
//  2. ohne Konto: öffentliche Moscheeseite. Ihre Daten stehen seit 12/2026 verschlüsselt in <script id="screen-payload">:
//     Base64, 16 Bytes Zufall, danach JSON, jedes Byte mit dem Zufall und einem Schlüssel aus Mawaqits Skript verknüpft.
import { nativeFetchText } from './native.js';

const KEY0 = 'k3Yq9vT2mW8xR4pL7nB1cZ6hJ0sD5fGa';
let key = KEY0;

function xorDecode(bin, k) {
  if (bin.length <= 16 || k.length !== 32) return null;
  const out = new Uint8Array(bin.length - 16);
  for (let i = 16; i < bin.length; i++) out[i - 16] = bin.charCodeAt(i) ^ bin.charCodeAt((i - 16) % 16) ^ k.charCodeAt((i - 16) % 32);
  try { return JSON.parse(new TextDecoder().decode(out)); } catch (e) { return null; }
}
// Neuer Schlüssel, falls Mawaqit ihn tauscht: steht im Skript der Seite vor getElementById("screen-payload")
async function findKey(html) {
  for (const m of html.matchAll(/src="(\/build\/[^"]+\.js)"/g)) {
    let js;
    try { js = await nativeFetchText('https://mawaqit.net' + m[1]); } catch (e) { continue; }
    const q = js.indexOf('screen-payload');
    if (q < 0) continue;
    const hit = [...js.slice(Math.max(0, q - 800), q).matchAll(/"([A-Za-z0-9]{32})"/g)].pop();
    if (hit) return hit[1];
  }
  return null;
}
// Daten der Moscheeseite (mit calendar) oder null
export async function pagePayload(html) {
  const m = /id="screen-payload"[^>]*>\s*([^<]+?)\s*<\/script>/.exec(html);
  if (!m) return null;
  let bin;
  try { bin = atob(m[1]); } catch (e) { return null; }
  let d = xorDecode(bin, key);
  if (!d || !d.calendar) {
    const k = await findKey(html);
    d = k ? xorDecode(bin, k) : null;
    if (d && d.calendar) key = k;
  }
  return d && Array.isArray(d.calendar) ? d : null;
}

const unescape = s => s.replace(/&quot;/g, '"').replace(/&#0?39;/g, "'").replace(/&lt;/g, '<').replace(/&gt;/g, '>').replace(/&amp;/g, '&');
const num = (html, name) => { const r = new RegExp('let ' + name + ' = (-?[0-9.]+)').exec(html); return r ? +r[1] : 0; };

// Mit Konto: Jahr und Angaben über die Schnittstelle
async function apiTimes(uuid, token) {
  if (!uuid || !token) return null;
  try {
    const j = JSON.parse(await nativeFetchText('https://mawaqit.net/api/2.0/mosque/' + encodeURIComponent(uuid) + '/prayer-times', 'Api-Access-Token', token));
    return j && Array.isArray(j.calendar) ? j : null;
  } catch (e) { return null; }
}

// Moschee finden: {slug} / {id} (Seite) oder {uuid, token} (Schnittstelle) -> {slug, name, country, timezone, lat, lon, uuid} oder null
export async function resolveMosque(ref) {
  const api = await apiTimes(ref.uuid, ref.token);
  if (api) {
    const tail = String(api.url || '').split('/').pop();
    const slug = tail && tail !== 'id' ? tail : ref.slug;
    if (slug) return { slug, uuid: ref.uuid, name: (api.name || api.label || slug).trim(), country: api.countryCode || '', timezone: api.timezone || '', lat: api.latitude || 0, lon: api.longitude || 0 };
  }
  if (!ref.slug && !ref.id) return null;
  const html = await nativeFetchText('https://mawaqit.net/de/' + (ref.id ? 'id/' + encodeURIComponent(ref.id) : encodeURIComponent(ref.slug)));
  const c = /rel="canonical"\s+href="https:\/\/mawaqit\.net\/[a-z]{2}\/([^"/?#]+)"/i.exec(html) || /href="https:\/\/mawaqit\.net\/[a-z]{2}\/([^"/?#]+)"\s+rel="canonical"/i.exec(html);
  const slug = (c && c[1] !== 'id' && c[1]) || ref.slug;
  if (!slug || !(await pagePayload(html))) return null;
  // Name aus der Überschrift (voller Name, z. B. "DMK e.V - Braunschweig"), sonst aus og:title
  const h1 = /<h1>([\s\S]*?)<\/h1>/.exec(html);
  const t = (h1 && [, h1[1].replace(/<[^>]*>/g, ' ').replace(/\s+/g, ' ')]) || /property="og:title" content="([^"]*)"/.exec(html);
  const loc = /let locale = '([^']*)'/.exec(html);
  const u = /\/api\/2\.0\/mosque\/([0-9a-f-]{36})\//.exec(html);
  return {
    slug, name: (t && unescape(t[1]).trim()) || slug, country: loc ? loc[1].split('-').pop() : '', timezone: '',
    lat: num(html, 'latitude'), lon: num(html, 'longitude'), uuid: u ? u[1] : (ref.uuid || ''),
  };
}

// Jahreskalender: mit Konto über die Schnittstelle, sonst (oder wenn das scheitert) über die Seite
export async function fetchCalendar(slug, uuid, token) {
  const api = await apiTimes(uuid, token);
  if (api) return { cal: api.calendar, tz: api.timezone || '' };
  const d = await pagePayload(await nativeFetchText('https://mawaqit.net/de/' + encodeURIComponent(slug)));
  if (!d) throw new Error('mawaqit page');
  return { cal: d.calendar, tz: d.timezone || '' };
}
