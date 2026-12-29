const {chromium}=require('/home/fares/Dokumente/PlatformIO/Projects/adhan-wecker/tools/anleitung/node_modules/playwright-core');// Vorschau aller Bilal-E-Mails: node mail.js <Ausgabeordner>
const OUT=require('path').resolve(process.argv[2]);const fs=require('fs');
(async()=>{
 const src=fs.readFileSync('/home/fares/Dokumente/PlatformIO/Projects/adhan-wecker/zentrale/src/mail.js','utf8').replace(/^import .*$/m,'');fs.writeFileSync(OUT+'/mail.mjs',src);
 const M=await import(OUT+'/mail.mjs');
 const b=await chromium.launch({executablePath:'/usr/bin/google-chrome'});
 const mk=async(w,h,mob)=>{const c=await b.newContext({viewport:{width:w,height:h},deviceScaleFactor:1});await c.route('**/adhan-wecker/bilal/assets/img/**',r=>r.fulfill({path:'/home/fares/Dokumente/PlatformIO/Projects/adhan-wecker/website/assets/img/'+r.request().url().split('/').pop()}));const p=await c.newPage();p.on('pageerror',e=>console.log('FEHLER',e.message));p.on('console',m=>m.type()=='error'&&console.log('KONSOLE',m.text().slice(0,200)));return p};
 const N={ar:'أحمد',de:'Ahmad',en:'Ahmad'},A={};
 const pay={revolut:'https://revolut.me/x',paypal:'https://paypal.me/x',iban:'DE89370400440532013000',bic:'COBADEFFXXX',holder:'Max Beispiel'},W={ar:['إلى أمي الغالية','جعل الله الأذان نورًا في قلبك\nوكل صلاة في ميزان حسناتك','من القلب، أحمد'],de:['Für meine liebe Mutter','Möge Allah den Azan zu einem Licht\nin deinem Herzen machen.','Von Herzen, Ahmad'],en:['To my dear mother','May Allah make the Azan a light\nin your heart.','With love, Ahmad']};
 for(const l of['ar','de','en']){const o={name:N[l],price:'50 €',ship:'extra',shipcost:'5 €',note:'',link:'https://x/',pay};A['danke-'+l]=M.thanksMail(l,N[l]);A['preis-'+l]=M.offerMail(l,o);A['bestellt-'+l]=M.orderMail(l,{...o,order:{color:'weiss',name:N[l],street:'Musterweg 5',zip:'38100',city:'Braunschweig',country:'Deutschland',ded:{head:W[l][0],text:W[l][1],sign:W[l][2]}}})}
 A['du-de']=M.ownerMail({name:'Ahmad Beispiel',email:'ahmad@example.com',phone:'+49 151 00000000',lang:'ar',message:''},'https://x/#anfrage=1');
 for(const w of[660,375]){const p=await mk(w,700);for(const k in A){await p.setContent(A[k].html,{waitUntil:'networkidle'});const o=await p.evaluate(()=>[document.documentElement.scrollWidth-innerWidth,[...document.images].filter(i=>!i.naturalWidth).length]);if(o[0]>0||o[1])console.log(k,w,o);await p.screenshot({path:OUT+'/'+k+'-'+w+'.png',fullPage:true})}}
 await b.close()})()
