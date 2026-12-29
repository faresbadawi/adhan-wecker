// Azan-Bildschirm der Uhr aus dem Simulator: ui/<sprache>-azan-uhr.png
const {chromium}=require('../../tools/anleitung/node_modules/playwright-core');const fs=require('fs');
(async()=>{const b=await chromium.launch({executablePath:'/usr/bin/google-chrome',headless:true});
await Promise.all(['ar','de','en'].map(async l=>{const p=await b.newPage();await p.goto('http://localhost:5176/rechtliches.html');
const u=await p.evaluate(async l=>{await new Promise(r=>{const q=document.createElement('script');q.src='/sim/out/bilal-sim.js';q.onload=r;document.head.append(q)});const d0=Date.parse('2026-12-13T21:21:32+01:00')-Date.now()-6500,o=Date.now.bind(Date);Date.now=()=>o()+d0;const M=await window.BilalSim({locateFile:f=>'/sim/out/'+f});
M.ccall('sim_init',null,['string'],[l]);const w=ms=>new Promise(async r=>{const e=performance.now()+ms;while(performance.now()<e){M.ccall('sim_tick',null,[],[]);await new Promise(x=>setTimeout(x,15))}r()});await w(4500);
M.ccall('sim_azan','number',['number','string'],[1,'Islam Sobhi']);await w(2500);const c=document.createElement('canvas');const n=M.HEAPU8.length&&[480,320];c.width=480;c.height=320;const x=c.getContext('2d'),i=x.createImageData(480,320);const q=M._sim_frame();i.data.set(M.HEAPU8.subarray(q,q+480*320*4));x.putImageData(i,0,0);return c.toDataURL()},l);
fs.writeFileSync(__dirname+`/ui/${l}-azan-uhr.png`,Buffer.from(u.split(',')[1],'base64'));await p.close()}));await b.close()})();
