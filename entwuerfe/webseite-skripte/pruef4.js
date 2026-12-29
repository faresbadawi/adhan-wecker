// node pruef4.js ausgabe sprache handy|pc : Aufbau, Handy-Szene, Muezzin-Fenster, Paar
const { chromium } = require('../../tools/anleitung/node_modules/playwright-core');
(async()=>{const [,,S,l,g]=process.argv,h=g=='handy';const b=await chromium.launch({executablePath:'/usr/bin/google-chrome',headless:true,args:['--use-gl=swiftshader','--enable-unsafe-swiftshader','--autoplay-policy=no-user-gesture-required']});
const p=await b.newPage({viewport:h?{width:390,height:844}:{width:1366,height:800},isMobile:h,hasTouch:h});const f=[];p.on('pageerror',e=>f.push(e.message));p.on('console',m=>m.type()=='error'&&f.push(m.text()));p.on('response',r=>r.status()>=400&&f.push(r.status()+r.url()));
await p.addInitScript(l=>localStorage.setItem('bilal-lang',l),l);await p.goto('http://localhost:5176/');await p.waitForTimeout(600);
const bild=n=>p.screenshot({path:`${S}/w-${g}-${l}-${n}.png`}),zu=async s=>{await p.evaluate(s=>{document.documentElement.style.scrollBehavior='auto';document.querySelector(s).scrollIntoView({block:'center',behavior:'instant'})},s);};
await zu('#design .duo');await p.waitForTimeout(1500);await bild('1paar');
await zu('#build');await p.waitForTimeout(2600);await bild('2offen');await p.waitForTimeout(1750);await bild('3mitte');await p.waitForTimeout(1900);await bild('4zu');
await p.click('#buildBtn');await p.waitForTimeout(2200);const o=await p.evaluate(()=>[document.querySelector('#build').className,document.querySelector('#buildBtn').innerText]);
await zu('#duett');await p.waitForTimeout(1500);await bild('5ruhe');await p.waitForTimeout(700);await bild('6tippt');await p.waitForTimeout(1500);await bild('7ruft');
await zu('#simStage');await p.waitForTimeout(4000);await p.click('#voiceBtn');await p.waitForTimeout(700);await bild('8voc');
const v={};v.alle=await p.locator('.voc-row').count();v.chips=await p.locator('.voc-chips button').count();await p.locator('.voc-chips button').nth(4).click();v.land=await p.locator('.voc-row').count();v.kopf=await p.locator('.voc-list h4').allInnerTexts();await p.waitForTimeout(200);await bild('9land');
await p.locator('.voc-play').first().click();await p.waitForTimeout(500);v.spielt=await p.locator('.voc-play.on').count();
await p.locator('.voc-chips button').first().click();await p.fill('.voc input',l=='ar'?'مكه':'mekka');v.suche=await p.locator('.voc-row').count();await p.fill('.voc input','zzzz');v.leer=await p.locator('.voc-none').count();
await p.fill('.voc input','');await p.locator('.voc-main').nth(3).click();v.offen=await p.evaluate(()=>document.querySelector('.voc').open);v.name=await p.innerText('#voiceName');await p.click('#azanBtn');await p.waitForTimeout(6500);await bild('10azan');
v.breit=await p.evaluate(()=>[document.documentElement.scrollWidth-innerWidth,innerWidth,visualViewport.width,scrollX]);console.log(g,l,JSON.stringify(o),JSON.stringify(v),f);await b.close()})().catch(e=>{console.log('FEHLER',process.argv.slice(3),e.message);process.exit(1)});
