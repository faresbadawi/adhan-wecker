// node pruef.js ausgabe sprache handy|pc
const { chromium } = require('../../tools/anleitung/node_modules/playwright-core');
(async()=>{const [,,S,l,g]=process.argv,h=g=='handy';
const b=await chromium.launch({executablePath:'/usr/bin/google-chrome',headless:true,args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']});
const p=await b.newPage({viewport:h?{width:390,height:844}:{width:1366,height:800},isMobile:h,hasTouch:h,deviceScaleFactor:1});
const f=[];p.on('console',m=>m.type()=='error'&&f.push(m.text()));p.on('pageerror',e=>f.push(e.message));p.on('response',r=>r.status()>=400&&f.push(r.status()+' '+r.url()));
await p.emulateMedia({reducedMotion:process.argv[5]||'reduce'});
await p.goto('http://localhost:5176/?lang='+l);await p.waitForTimeout(1500);
const H=await p.evaluate(()=>document.documentElement.scrollHeight);
for(let y=0;y<H;y+=600){await p.evaluate(y=>scrollTo(0,y),y);await p.waitForTimeout(70);}
const info=await p.evaluate(()=>({breit:document.documentElement.scrollWidth-innerWidth,kaputt:[...document.images].filter(i=>i.complete&&!i.naturalWidth).map(i=>i.src)}));
const zeig=async(sel,n,k=0)=>{const e=(await p.$$(sel))[k];if(!e)return console.log('fehlt',sel);await e.evaluate(e=>e.scrollIntoView({block:'center',behavior:'instant'}));await p.waitForTimeout(900);await p.screenshot({path:`${S}/p-${g}-${l}-${n}.png`});};
await p.evaluate(()=>scrollTo({top:0,behavior:'instant'}));await p.waitForTimeout(800);await p.screenshot({path:`${S}/p-${g}-${l}-0top.png`});
for(const q of [.1,.5,.92]){await p.evaluate(q=>{const r=document.getElementById('reveal'),t=r.getBoundingClientRect().top+scrollY;scrollTo({top:t+(r.offsetHeight-innerHeight)*q,behavior:'instant'})},q);await p.waitForTimeout(1500);await p.screenshot({path:`${S}/p-${g}-${l}-1hero${q}.png`});}await zeig('.slide','2slide',1);await zeig('.duo','3duo');await zeig('.frame','4life',2);await zeig('.gift img','5gift');
if(l=='ar'||h){await p.evaluate(()=>document.getElementById('power').click());await p.waitForTimeout(7000);await zeig('canvas[data-engine]','6sim');}
console.log(g,l,JSON.stringify(info),f.slice(0,5));await b.close()})();
