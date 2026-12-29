// node pruef2.js ausgabe sprache handy|pc : neue Abschnitte
const { chromium } = require('../../tools/anleitung/node_modules/playwright-core');
(async()=>{const [,,S,l,g]=process.argv,h=g=='handy';const b=await chromium.launch({executablePath:'/usr/bin/google-chrome',headless:true});
const p=await b.newPage({viewport:h?{width:390,height:844}:{width:1366,height:800},isMobile:h,hasTouch:h});const f=[];p.on('pageerror',e=>f.push(e.message));p.on('response',r=>r.status()>=400&&f.push(r.status()+r.url()));
await p.addInitScript(l=>localStorage.setItem('bilal-lang',l),l);await p.emulateMedia({reducedMotion:'reduce'});await p.goto('http://localhost:5176/');await p.waitForTimeout(1200);
for(const s of ['.life-grid','#inside','#remote','#box']){const e=await p.$(s);await e.scrollIntoViewIfNeeded();await p.evaluate(s=>document.querySelectorAll(s+' img').forEach(i=>i.loading='eager'),s);await p.waitForTimeout(700);await e.screenshot({path:`${S}/z-${g}-${l}-${s.replace(/\W/g,'')}.png`});}
console.log(g,l,await p.evaluate(()=>document.documentElement.scrollWidth-innerWidth),await p.evaluate(()=>[...document.images].filter(i=>i.src&&i.complete&&!i.naturalWidth).length),f);await b.close()})();
