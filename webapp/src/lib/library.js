// Azan-Bibliothek auf GitHub Pages (tools/library.py): Liste aller Stimmen, Hörprobe auf dem Handy,
// Laden auf die Uhr (die Uhr holt die Dateien selbst und prüft die Unterschrift der Liste).
import { lang } from './i18n.js';

// Entwicklung am PC (npm run dev): über den Proxy in vite.config.js, andere Quelle mit LIB=https://… npm run dev
export const LIB_BASE = import.meta.env.DEV ? '/lib/' : 'https://faresbadawi.github.io/adhan-wecker/azans/';
const KEY = 'bilal-library';

// Liste laden; ohne Internet die zuletzt gesehene (nur für Namen und Größen, geladen wird ohnehin auf der Uhr)
export async function loadLibrary() {
  const ctl = new AbortController();
  const tm = setTimeout(() => ctl.abort(), 8000);
  try {
    const r = await fetch(LIB_BASE + 'library.json?t=' + Math.floor(Date.now() / 60000), { cache: 'no-cache', signal: ctl.signal }) // GitHub Pages hält sonst bis zu 10 Min. die alte Liste;
    if (!r.ok) throw new Error('http ' + r.status);
    const d = await r.json();
    try { localStorage.setItem(KEY, JSON.stringify(d)); } catch (e) { /* voll */ }
    return { voices: d.voices || [], online: true };
  } catch (e) {
    let d = null;
    try { d = JSON.parse(localStorage.getItem(KEY) || 'null'); } catch (e2) { /* kaputt */ }
    return { voices: (d && d.voices) || [], online: false };
  } finally { clearTimeout(tm); }
}

export const libName = v => (v && v.name && (v.name[lang()] || v.name.en || v.name.ar)) || '';
export const libBytes = v => ((v.files.n && v.files.n[0]) || 0) + ((v.files.f && v.files.f[0]) || 0);

// Hörprobe einer noch nicht geladenen Stimme direkt auf dem Handy; gleicher Knopf noch einmal = Stopp
let audio = null, playingKey = '';
export function libPlay(id, fajr, onChange) {
  const key = id + '|' + (fajr ? 'fajr' : '');
  const was = playingKey;
  libStop();
  if (was === key) { onChange(''); return; }
  audio = new Audio(LIB_BASE + id + (fajr ? '_fajr' : '') + '.mp3');
  playingKey = key;
  const end = () => { if (playingKey === key) { playingKey = ''; onChange(''); } };
  audio.addEventListener('ended', end);
  audio.addEventListener('error', end);
  audio.play().catch(end);
  onChange(key);
}
export function libStop() {
  if (audio) { audio.pause(); audio.src = ''; audio = null; }
  playingKey = '';
}

// Eigenen Azan für die Bibliothek einsenden (schon auf dem Handy komprimiert). Landet in der Zentrale des
// Herausgebers; erst wenn er ihn annimmt, erscheint er in der Bibliothek.
export const ZENTRALE = 'https://bilal-zentrale.stretching-reminder-worker.workers.dev';
export async function submitAzan(meta, normal, fajr) {
  const fd = new FormData();
  fd.append('meta', JSON.stringify(meta));
  fd.append('n', normal, 'azan.mp3');
  if (fajr) fd.append('f', fajr, 'fajr.mp3');
  const r = await fetch(ZENTRALE + '/api/submit', { method: 'POST', body: fd });
  if (!r.ok) throw new Error('http ' + r.status);
  return r.json();
}
