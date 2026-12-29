// Nach "vite build --mode sim": Wecktöne und Vorschaubilder der Uhr dazulegen; kein Service Worker, kein Manifest.
import { cpSync, rmSync, readFileSync, writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
const at = p => fileURLToPath(new URL('../../' + p, import.meta.url)), out = at('website/sim/app/');
cpSync(at('data/sounds'), out + 'sounds', { recursive: true });
cpSync(at('data/www/bg'), out + 'bg', { recursive: true });
for (const f of ['sw.js', 'manifest.json']) rmSync(out + f, { force: true });
const h = out + 'index.html';
writeFileSync(h, readFileSync(h, 'utf8').replace(/<link rel="manifest"[^>]*>\s*/, ''));
