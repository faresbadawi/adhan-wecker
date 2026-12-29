// Baut die Web-App nach ../data/www (LittleFS der Uhr). Die Hintergrund-Vorschauen in data/www/bg
// erzeugt tools/gen_assets.py, deshalb wird der Zielordner nicht geleert (siehe scripts/clean.js).
import { defineConfig } from 'vite';
import react from '@vitejs/plugin-react';

// Modi: Standard = Uhr (../data/www); app = Bündel in der Android-App (nur Handy-Betrieb, Pfade ab /);
// sim = App im Simulator der Zentrale (../website/sim/app, verbunden mit dem Bilal daneben, siehe src/lib/simclock.js);
// pwa = Web-App für Handys ohne Uhr im Netz (../pwa, relative Pfade, damit sie auch in einem Unterordner läuft)
export default defineConfig(({ mode }) => ({
  plugins: [react()],
  base: mode === 'pwa' || mode === 'sim' ? './' : '/',
  build: {
    outDir: mode === 'pwa' ? '../pwa' : mode === 'sim' ? '../website/sim/app' : '../data/www',
    emptyOutDir: mode === 'pwa' || mode === 'sim',
    assetsDir: 'assets',
    cssCodeSplit: false,
    modulePreload: false,
    chunkSizeWarningLimit: 3000,
    rollupOptions: { output: { entryFileNames: mode === 'sim' ? 'assets/app-[hash].js' : 'assets/app.js', chunkFileNames: 'assets/[name]-[hash].js', assetFileNames: mode === 'sim' ? 'assets/[name]-[hash][extname]' : 'assets/[name][extname]' } },
  },
  // Entwicklung am PC: API-Aufrufe an die echte Uhr weiterreichen (andere Adresse: CLOCK=http://192.168.x.y npm run dev)
  server: { proxy: {
    '/api': process.env.CLOCK || 'http://azan-clock.local', '/bg': process.env.CLOCK || 'http://azan-clock.local',
    // Azan-Bibliothek (src/lib/library.js)
    '/lib': { target: process.env.LIB || 'https://faresbadawi.github.io/adhan-wecker/azans', changeOrigin: true, secure: false, rewrite: p => p.replace(/^\/lib/, '') },
  } },
}));
