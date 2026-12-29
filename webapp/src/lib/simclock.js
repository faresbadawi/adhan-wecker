// Simulator der Zentrale (vite --mode sim, website/simulator.html): Diese App ist mit dem Bilal daneben verbunden.
// Hier antwortet statt der Uhr dieses Modul auf /api/… – im selben Format wie src/services/web_server.cpp –
// und gibt alles an den Bildschirm weiter (window.parent.bilal). Betrifft nur diesen Simulator, keine echte Uhr.
import { DAILY, KEYS, hm, zoned, addDays, dayTimes, ensureData, maxDelay, epochOf } from './times.js';
import { HOLIDAYS } from './phone.js';
import { LIB_BASE } from './library.js';

const B = window.parent !== window && window.parent.bilal;
const five = v => Object.fromEntries(DAILY.map(k => [k, v]));
const read = (k, d) => { try { return { ...d, ...JSON.parse(localStorage.getItem(k) || '{}') }; } catch (e) { return { ...d }; } };
const PAGES = { clock: 0, prayer: 1, weather: 2, calendar: 3, night: 5, moon: 6 }; // ui::Page
let S = read('sim:S', {
  city: 'Braunschweig', country: 'DE', latitude: 52.2689, longitude: 10.5268, method: 3, madhhab: 0, offsets: five(0),
  alarmGentle: true, azan: five(true), volume: 15, azanVolume: five(90), azanDelay: five(0), azanRemind: five(0),
  azanOnClock: true, azanMaxSec: 0, azanRamadan: 0, brightness: 100, autoDim: false, showNight: true, tahajjud: { on: false, offset: 0 }, nightBrightness: 34,
  background: 'noir', colors: { main: '#FFF4E6', accent: '#E8A04E', muted: '#A08E7C' }, alarms: [], alarmsMax: 10,
  source: 'calculated', mawaqit: { slug: '', name: '', uuid: '', api: false },
  pages: ['prayer', 'clock', 'weather', 'calendar', 'night', 'moon'].map(id => ({ id, on: true })), timezone: 'Europe/Berlin', rotate: { seconds: 0, pages: [] },
});
const X = read('sim:X', { voices: ['alafasy'], voice: 'alafasy', sound: 'classic', name: 'Bilal', enabled: true, auto: true });
const keep = () => { try { localStorage.setItem('sim:S', JSON.stringify(S)); localStorage.setItem('sim:X', JSON.stringify(X)); } catch (e) { /* voll */ } };
const own = {}; // eigene Azane (nur bis zum Neuladen)
const rgb = h => parseInt(h.slice(1), 16);
const lang = () => { const l = localStorage.getItem('lang') || 'de'; return l === 'tr' ? 'en' : l; }; // Türkisch gibt es nur in der App

// ---------- Zeiten: dieselbe Quelle wie die Uhr (Aladhan), ohne Netz die eigene Berechnung
const nowZ = () => { const z = zoned(Date.now(), S.timezone); return { ...z, min: Math.floor(z.sec / 60), dow: new Date(Date.UTC(z.y, z.m - 1, z.d, 12)).getUTCDay() }; };
const day = (z, n = 0) => { const d = n ? addDays(z.y, z.m, z.d, n) : z; return { ...dayTimes(S, d.y, d.m, d.d), key: d.y * 10000 + d.m * 100 + d.d }; };
function nextOf(z, a, b) {
  for (const k of DAILY) { const at = a.min[KEYS.indexOf(k)] * 60; if (at > z.sec) return { key: k, seconds: at - z.sec }; }
  return { key: 'fajr', seconds: b.min[0] * 60 + 86400 - z.sec };
}
function night(z, y, a, b) {
  const before = z.sec < a.min[0] * 60, start = before ? y.min[4] - 1440 : a.min[4], end = before ? a.min[0] : b.min[0] + 1440;
  const last = start + Math.floor((2 * (end - start) + 1) / 3);
  return { lastThird: hm(last), fajr: hm(end), sunrise: hm(z.sec < a.min[1] * 60 ? a.min[1] : b.min[1]), seconds: last * 60 - z.sec, left: end - last, alarm: S.tahajjud.on };
}

// ---------- Bildschirm: alles neu anwenden (nach einem Neustart) oder nur, was sich geändert hat
let shown = {};
async function apply(all) {
  if (!B) return;
  if (all) shown = {};
  const ch = (k, v) => { const j = JSON.stringify(v); if (shown[k] === j) return false; shown[k] = j; return true; };
  const z = nowZ(), off = Math.round((epochOf(z.y, z.m, z.d, 0, 'UTC') + z.sec * 1000 - Date.now()) / 900000) * 900;
  if (ch('ort', [S.latitude, S.longitude, S.city, off])) B.place({ lat: S.latitude, lng: S.longitude, name: S.city, off });
  const days = [-1, 0, 1].map(n => day(z, n));
  if (ch('zeit', days.map(d => [d.key, d.min]))) days.forEach((d, i) => B.call('sim_times', [i, d.key, ...d.min]));
  if (ch('farbe', S.colors)) B.call('sim_palette', [rgb(S.colors.main), rgb(S.colors.accent), rgb(S.colors.muted)]);
  if (ch('bild', [S.background, S.background === 'custom' && bgVer])) background();
  if (ch('seiten', S.pages)) B.call('sim_pages', [S.pages.filter(p => p.on).map(p => PAGES[p.id]).join('')]);
  if (ch('wecker', nextAlarm(z))) B.call('sim_alarm_next', [nextAlarm(z)]);
  light(z);
}
function light(z) {
  const a = day(z), dark = S.autoDim && (z.min >= a.min[5] || z.min < a.min[0]) && !ring;
  B.light(ring ? 100 : dark ? Math.min(S.nightBrightness, S.brightness) : S.brightness);
}
// Eigenes Hintergrundbild: das vorbereitete Bild der App (480x320), für den feinen Bildschirm verdoppelt
let bgVer = 0;
window.simBg = n => (n === 'custom' ? localStorage.getItem('sim:bg') || '' : 'bg/' + encodeURIComponent(n) + '.jpg');
async function background() {
  const src = S.background === 'custom' && localStorage.getItem('sim:bg');
  if (!src) { B.call('sim_background', [S.background === 'custom' ? 'noir' : S.background]); return; }
  const im = new Image(); im.src = src; await im.decode();
  const c = document.createElement('canvas'); c.width = 960; c.height = 640; const x = c.getContext('2d'); x.imageSmoothingQuality = 'high'; x.drawImage(im, 0, 0, 960, 640);
  const p = x.getImageData(0, 0, 960, 640).data, o = new Uint8Array(960 * 640 * 2);
  for (let i = 0, j = 0; i < p.length; i += 4) { const v = (p[i] >> 3) << 11 | (p[i + 1] >> 2) << 5 | p[i + 2] >> 3; o[j++] = v >> 8; o[j++] = v & 255; }
  B.pixels(o);
}
async function pngOf(bin) { // RGB565 der App -> PNG (verlustfrei, die Vorschau ist zu klein)
  const d = new Uint8Array(await bin.arrayBuffer()), c = document.createElement('canvas'); c.width = 480; c.height = 320;
  const x = c.getContext('2d'), im = x.createImageData(480, 320);
  for (let i = 0; i < 480 * 320; i++) { const v = d[2 * i] << 8 | d[2 * i + 1]; im.data.set([(v >> 11) << 3, (v >> 5 & 63) << 2, (v & 31) << 3, 255], 4 * i); }
  x.putImageData(im, 0, 0); return c.toDataURL('image/png');
}

// ---------- Azan und Wecker
let azan = null, ring = null, snooze = null, tm = 0;
const url = (id, fajr) => (id === 'custom' ? (fajr && own.fajr) || own.normal || own.fajr : LIB_BASE + id + (fajr && hasFajr(id) ? '_fajr' : '') + '.mp3');
let lib = null;
const loadLib = () => fetch(LIB_BASE + 'library.json').then(r => r.json()).then(d => { lib = d.voices || []; }).catch(() => {});
const hasFajr = id => { const v = (lib || []).find(x => x.id === id); return !v || !!(v.files && v.files.f); };
const nameOf = id => { const v = (lib || []).find(x => x.id === id); return ((v && (v.name.en || v.name.de)) || (id === 'alafasy' ? 'Mishary Alafasy' : id)).replace(/^(Sheikh|Shaykh|Imam|Qari)\s+/i, ''); };
function stopAzan() { if (!azan) return; azan = null; clearTimeout(tm); B.stop(); B.call('sim_azan_at', [0, 0, 0, '']); }
function startAzan(k, { id = X.voice, preview = '', label = '', sec = 0, src } = {}) {
  if (ring) stopRing(); else B.stop();
  clearTimeout(tm);
  azan = { key: k, preview };
  B.call('sim_azan_at', [1, KEYS.indexOf(k), preview || label ? 1 : 0, label]);
  B.play(src || url(id, k === 'fajr'), (S.azanVolume[k] ?? 90) / 100, false, stopAzan);
  if (sec) tm = setTimeout(stopAzan, sec * 1000);
}
function stopRing() { if (!ring) return; ring = null; B.stop(); B.call('sim_alarm', [0, 0, 0, '']); light(nowZ()); }
function startRing(a, z) {
  ring = { a, t: Date.now() };
  const name = a.night ? { ar: 'الثلث الأخير من الليل', de: 'Letztes Drittel der Nacht' }[lang()] || 'Last third of the night' : a.name || '';
  B.call('sim_alarm', [1, Math.floor(z.min / 60), z.min % 60, name]);
  B.play('sounds/' + X.sound + '.mp3', S.alarmGentle ? Math.min(2, S.volume) / 21 : S.volume / 21, true);
  light(z);
}
function nextAlarm(z) {
  let best = -1, delta = 1e9;
  for (const a of S.alarms) {
    if (!a.on || !a.days) continue;
    const m = +a.time.slice(0, 2) * 60 + +a.time.slice(3, 5);
    for (let d = 0; d < 8; d++) {
      if (!(a.days & 1 << (z.dow + d) % 7) || (d === 0 && m <= z.min)) continue;
      if (d * 1440 + m - z.min < delta) { delta = d * 1440 + m - z.min; best = m; }
      break;
    }
  }
  if (S.tahajjud.on) {
    const n = night(z, day(z, -1), day(z), day(z, 1)), s = n.seconds + Math.min(S.tahajjud.offset, n.left) * 60;
    if (s > 0 && s / 60 < delta) best = Math.round((z.sec + s) / 60) % 1440;
  }
  return best;
}

// Jede Sekunde, wie refreshEverySecond() auf der Uhr
let lastMin = -1, rotated = 0;
function second() {
  if (!B || !B.ready()) return;
  const z = nowZ();
  if (ring) {
    const t = Date.now() - ring.t;
    if (t > 600000) stopRing();
    else if (S.alarmGentle) { const a = Math.min(2, S.volume); B.volume((a + (S.volume - a) * Math.min(1, t / 60000)) / 21); }
  } else if (snooze && Date.now() >= snooze.at) { const a = snooze.a; snooze = null; startRing(a, z); }
  if (z.min !== lastMin) {
    const first = lastMin < 0; lastMin = z.min;
    apply();
    if (!first) {
      const a = day(z), ram = a.hijri.month === 9 && S.azanRamadan;
      const due = DAILY.find((k, i) => S.azan[k] && S.azanOnClock && a.min[KEYS.indexOf(k)] + Math.min(S.azanDelay[k] || 0, maxDelay(a.min, i)) === z.min);
      const n = night(z, day(z, -1), a, day(z, 1)), ns = n.seconds + Math.min(S.tahajjud.offset, n.left) * 60;
      const alarm = S.alarms.find(x => x.on && x.days & 1 << z.dow && x.time === hm(z.min)) || (S.tahajjud.on && ns <= 0 && ns > -60 && { night: true });
      if (due) startAzan(due, { sec: S.azanMaxSec, src: ram && own.ramadan && (ram === 1 || due === 'maghrib') ? own.ramadan : undefined });
      else if (alarm && !azan) { snooze = null; startRing(alarm, z); }
    }
  }
  if (S.rotate.seconds && !azan && !ring && Date.now() - Math.max(rotated, B.touched()) > S.rotate.seconds * 1000) {
    rotated = Date.now();
    B.call('sim_next', [S.rotate.pages.reduce((m, p) => m | 1 << PAGES[p], 0)]);
  }
}

// ---------- Antworten im Format der Uhr
function status() {
  const z = nowZ(), y = day(z, -1), a = day(z), b = day(z, 1), w = B && B.weather();
  const { left, ...n } = night(z, y, a, b);
  return {
    lang: lang(),
    device: { name: X.name, firmware: (B && B.version()) || '', model: 'bilal35', led: true, host: 'bilal.local', ip: 'Simulator', appUrl: '', pwaUrl: '', setupDone: true, uptime: Math.floor(performance.now() / 1000), fsUsed: 3400000, fsTotal: 9000000, appUsed: 3100000, appTotal: 3500000 },
    wifi: { connected: true, ssid: 'Bilal', bars: 4 },
    location: { city: S.city, country: S.country },
    time: { date: `${z.y}-${String(z.m).padStart(2, '0')}-${String(z.d).padStart(2, '0')}`, clock: hm(z.min) + ':' + String(z.sec % 60).padStart(2, '0'), weekday: z.dow },
    prayer: { times: Object.fromEntries(KEYS.map((k, i) => [k, hm(a.min[i])])), next: nextOf(z, a, b), hijri: a.hijri, holiday: HOLIDAYS(a.hijri.month, a.hijri.day), friday: z.dow === 5 },
    night: n, azan: { playing: !!azan, preview: azan ? azan.preview : '' }, ...(w ? { weather: { ...w, day: z.min >= a.min[1] && z.min < a.min[4] } } : {}),
  };
}
const settings = () => ({ ...S, azanDelayMax: Object.fromEntries(DAILY.map((k, i) => [k, maxDelay(day(nowZ()).min, i)])) });
const merge = (a, b) => { const o = { ...a }; for (const [k, v] of Object.entries(b)) o[k] = v && typeof v === 'object' && !Array.isArray(v) && o[k] && typeof o[k] === 'object' ? { ...o[k], ...v } : v; return o; };
function save(part) {
  const { ownStore, timezone, ...rest } = part, n = merge(S, rest);
  if (timezone) n.timezone = typeof timezone === 'object' ? timezone.name : timezone;
  if (!(Math.abs(n.latitude) <= 90 && Math.abs(n.longitude) <= 180) || n.alarms.length > n.alarmsMax || n.source === 'mawaqit') return false; // Moscheezeiten kann nur die echte Uhr laden
  try { zoned(Date.now(), n.timezone); } catch (e) { return false; }
  S = n; keep(); apply();
  ensureData(S).then(neu => { if (neu) { apply(); window.dispatchEvent(new Event('bilal-data')); } });
  return true;
}
const voices = () => ({ list: [...X.voices, ...(own.normal || own.fajr ? ['custom'] : [])], own: { normal: own.nn || 0, fajr: own.fn || 0, ramadan: own.rn || 0 }, where: {}, free: 5000000, sd: false, store: 0, target: 'clock', selected: X.voice });
const sounds = () => ({ list: ['bells', 'calm', 'classic'], selected: X.sound });
const bgs = () => ['noir', 'hell', ...(localStorage.getItem('sim:bg') ? ['custom'] : [])];
let job = { state: 'idle', id: '', progress: 0 };

async function answer(path, q, body, post) {
  const b = body && !(body instanceof FormData) ? body : {}, bad = (c, e) => [c, { error: e }];
  switch (path) {
    case 'status': return [200, status()];
    case 'settings': return post && !save(b) ? bad(400, 'invalid') : [200, settings()];
    case 'azan/voices': return [200, voices()];
    case 'azan/voice': if (!voices().list.includes(b.id)) return bad(400, 'voice'); X.voice = b.id; keep(); return [200, voices()];
    case 'azan/install':
      if (post) { if (!lib) await loadLib(); if (!(lib || []).some(v => v.id === b.id)) return bad(409, 'voice'); job = { state: 'loading', id: b.id, progress: 60 }; if (!X.voices.includes(b.id)) X.voices.push(b.id); X.voice = b.id; keep(); return [202, job]; }
      if (job.state === 'loading') { const j = { ...job, state: 'done', progress: 100 }; job = { state: 'idle', id: '', progress: 0 }; return [200, j]; }
      return [200, job];
    case 'azan/test': startAzan(b.prayer === 'fajr' ? 'fajr' : 'dhuhr', { sec: 5 }); return [200, {}];
    case 'azan/preview': {
      const id = b.id || X.voice, k = DAILY.includes(b.prayer) ? b.prayer : 'dhuhr', src = id === 'ramadan' ? own.ramadan : undefined;
      if (id === 'ramadan' && !src) return bad(409, 'azan');
      startAzan(k, { id, src, preview: b.key || id, label: b.name && /^[\u0000-\u024f]+$/.test(b.name) ? b.name : nameOf(id) }); return [200, {}];
    }
    case 'azan/stop': stopAzan(); if (!ring) B.stop(); return [200, {}];
    case 'azan/upload': { const s = q.get('slot'), f = body.get('file'); own[s] = URL.createObjectURL(f); own[s[0] + 'n'] = f.size; return [200, voices()]; }
    case 'azan/delete': { const s = q.get('slot'); delete own[s]; delete own[s[0] + 'n']; if (X.voice === 'custom' && !own.normal && !own.fajr) { X.voice = 'alafasy'; keep(); } return [200, voices()]; }
    case 'sounds': return [200, sounds()];
    case 'sound': if (!sounds().list.includes(b.name)) return bad(400, 'sound'); X.sound = b.name; keep(); return [200, sounds()];
    case 'preview': if (azan || !sounds().list.includes(b.name)) return bad(400, 'sound'); B.play('sounds/' + b.name + '.mp3', S.volume / 21); return [200, {}];
    case 'backgrounds': return [200, bgs()];
    case 'background/upload': localStorage.setItem('sim:bg', await pngOf(body.get('bin'))); bgVer++; apply(); return [200, bgs()];
    case 'background/delete': localStorage.removeItem('sim:bg'); if (S.background === 'custom') { S.background = 'noir'; keep(); apply(); } return [200, bgs()];
    case 'device/lang': setTimeout(() => B.restart(b.lang), 800); return [200, {}];
    case 'device/restart': setTimeout(() => B.restart(lang()), 500); return [200, {}];
    case 'device/reset': setTimeout(() => { ['sim:S', 'sim:X', 'sim:bg'].forEach(k => localStorage.removeItem(k)); location.reload(); B.restart(lang()); }, 500); return [200, {}];
    case 'device/setup': case 'clientlog': case 'appurl': return [200, { ok: true }];
    case 'led': B.led(b.r | 0, b.g | 0, b.b | 0); return [200, {}];
    case 'fleet': if (post) { if (b.name) X.name = String(b.name).slice(0, 32); if (typeof b.enabled === 'boolean') X.enabled = b.enabled; keep(); } return [200, { enabled: X.enabled, name: X.name, id: 'SIMULATOR', contactAgo: 5 }];
    case 'peers': return [200, [{ name: X.name, ip: 'Simulator', model: 'bilal35', self: true }]];
    case 'selfupdate': if (typeof b.auto === 'boolean') { X.auto = b.auto; keep(); } return [200, { version: (B && B.version()) || '', build: 0, auto: X.auto, state: 'uptodate', progress: 0 }];
    case 'wifi/scan': return [200, [{ ssid: 'Bilal', bars: 4, secure: true }]];
    case 'wifi/connect': case 'wifi/forget': return [200, {}];
    default: return bad(503, 'simulator');
  }
}

// Alle Aufrufe an die Uhr abfangen, bevor die App startet
export function startSim() {
  const net = window.fetch.bind(window);
  window.fetch = async (u, opt = {}) => {
    if (typeof u !== 'string' || !u.startsWith('/api/')) return net(u, opt);
    const [p, q] = u.slice(5).split('?');
    let body = opt.body;
    if (typeof body === 'string') try { body = JSON.parse(body); } catch (e) { body = {}; }
    const [code, data] = await answer(p, new URLSearchParams(q || ''), body, opt.method === 'POST');
    return new Response(JSON.stringify(data), { status: code, headers: { 'Content-Type': 'application/json' } });
  };
  if (!B) return;
  loadLib();
  B.onEvent = (type, v) => {
    if (type === 1) stopAzan();
    if (type >= 2 && ring) { const a = ring.a; stopRing(); if (type === 3) snooze = { a, at: Date.now() + v * 60000 }; }
  };
  B.onStart = () => { azan = null; ring = null; B.stop(); apply(true); };
  B.demo = () => (azan ? stopAzan() : startAzan(nextOf(nowZ(), day(nowZ()), day(nowZ(), 1)).key, { label: nameOf(X.voice) }));
  B.playing = () => !!azan;
  B.onWeather = () => window.dispatchEvent(new Event('bilal-data')); // Startseite zeigt es sofort
  if (B.ready()) apply(true);
  ensureData(S).then(() => B.ready() && apply());
  setInterval(second, 1000);
}
