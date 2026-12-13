// Bildschirme der Uhr für die Anleitungen aus dem Simulator (website/sim, gleiche Software wie die Uhr, Beispielstadt Berlin)
// Voraussetzung: website/ über http://localhost:5176 erreichbar (z. B. python3 -m http.server 5176 -d website)
const { chromium } = require('playwright-core');
const fs = require('fs');
const path = require('path');
const OUT = path.join(__dirname, 'shots2');
const PAGES = { 1: 0, 2: 1, 3: 2, 4: 3, 5: 4, 6: 5, 7: 6 }; // Schlüssel der Anleitung -> ui::Page
(async () => {
  fs.mkdirSync(OUT, { recursive: true });
  const b = await chromium.launch({ executablePath: '/usr/bin/google-chrome', headless: true });
  for (const lang of ['ar', 'de', 'en']) {
    const p = await b.newPage({ viewport: { width: 1000, height: 700 } });
    const save = async name => {
      const url = await p.evaluate(() => document.getElementById('c').toDataURL('image/png'));
      fs.writeFileSync(path.join(OUT, `${lang}-dev-${name}.png`), Buffer.from(url.split(',')[1], 'base64'));
    };
    await p.goto(`http://localhost:5176/sim/test.html?lang=${lang}`, { waitUntil: 'load' });
    await p.waitForFunction(() => window.M, null, { timeout: 30000 });
    await p.waitForTimeout(1200);
    await save('splash');
    await p.waitForTimeout(9000); // Startbild vorbei, Zeiten und Wetter geladen
    for (const [k, page] of Object.entries(PAGES)) {
      await p.evaluate(n => window.M._sim_page(n), page);
      await p.waitForTimeout(1200);
      await save(k);
    }
    await p.evaluate(() => window.M._sim_setup(1));
    await p.waitForTimeout(800);
    await save('setup');
    await p.close();
    console.log(lang, 'fertig');
  }
  await b.close();
})();
