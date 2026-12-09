/**
 * wm_strings_ar.h – arabische Texte und eigenes Design für das WLAN-Einrichtungsportal
 * des Adhan-Weckers (Grundlage: wm_strings_en.h der Bibliothek WiFiManager 2.0.17).
 * Eingebunden über -DWM_STRINGS_FILE in platformio.ini.
 * Achtung: Der Build erkennt Änderungen an dieser Datei nicht (Makro-Include). Danach die
 * WiFiManager-Objekte löschen: find .pio/build -ipath '*wifimanager*' -name '*.o' -delete
 *
 * Original: english strings for
 * WiFiManager, a library for the ESP8266/Arduino platform
 * for configuration of WiFi credentials using a Captive Portal
 *
 * @author Creator tzapu
 * @author tablatronix
 * @version 0.0.0
 * @license MIT
 */

#ifndef _WM_STRINGS_AR_H_
#define _WM_STRINGS_AR_H_


#ifndef WIFI_MANAGER_OVERRIDE_STRINGS
// !!! ABOVE WILL NOT WORK if you define in your sketch, must be build flag, if anyone one knows how to order includes to be able to do this it would be neat.. I have seen it done..

// strings files must include a consts file!
#include "wm_consts_en.h" // include constants, tokens, routes

const char WM_LANGUAGE[] PROGMEM = "ar"; // i18n lang code

// Jeder Text steht in allen drei Sprachen in der Seite; sichtbar ist nur die gewählte (Klasse am <html>).
// Wahl oben auf jeder Seite, gemerkt im Browser; sonst Sprache des Handys, sonst die der Uhr (Klasse am <body>).
#define T3(ar, de, en) "<i class='L ar'>" ar "</i><i class='L de'>" de "</i><i class='L en'>" en "</i>"

const char HTTP_HEAD_START[]       PROGMEM = "<!DOCTYPE html>"
"<html lang='ar' dir='rtl'><head>"
"<meta name='format-detection' content='telephone=no'>"
"<meta charset='UTF-8'>"
"<meta  name='viewport' content='width=device-width,initial-scale=1,user-scalable=no'/>"
"<title>{v}</title>";

const char HTTP_SCRIPT[]           PROGMEM = "<script>function c(l){"
"document.getElementById('s').value=l.getAttribute('data-ssid')||l.innerText||l.textContent;"
"p = l.nextElementSibling.classList.contains('l');"
"document.getElementById('p').disabled = !p;"
"if(p)document.getElementById('p').focus();};"
"function f() {var x = document.getElementById('p');x.type==='password'?x.type='text':x.type='password';}"
"function L(l){var h=document.documentElement;h.className=l;h.lang=l;h.dir=l=='ar'?'rtl':'ltr';try{localStorage.setItem('wl',l)}catch(e){}}"
"function I(){var l='';try{l=localStorage.getItem('wl')||''}catch(e){}"
"if(!/^(ar|de|en)$/.test(l)){var n=(navigator.language||'').slice(0,2);l=/^(ar|de|en)$/.test(n)?n:(/^(ar|de|en)$/.test(document.body.className)?document.body.className:'ar')}"
"var h=document.documentElement;h.className=l;h.lang=l;h.dir=l=='ar'?'rtl':'ltr'}"
"</script>"; // @todo add button states, disable on click , show ack , spinner etc

// Kopf mit Emblem und Titel auf jeder Seite des Portals
const char HTTP_HEAD_END[]         PROGMEM = "</head><body class='{c}'><script>I()</script><div class='wrap'><nav class='lg'><a onclick=\"L('ar')\" class='ar'>العربية</a><a onclick=\"L('de')\" class='de'>Deutsch</a><a onclick=\"L('en')\" class='en'>English</a></nav><svg class='emb' viewBox='0 0 100 100'><g fill='none' stroke='#d4af6a' stroke-width='3'><rect x='22' y='22' width='56' height='56'/><rect x='22' y='22' width='56' height='56' transform='rotate(45 50 50)'/><circle cx='50' cy='50' r='19'/></g><path fill='#d4af6a' d='M57 41a13 13 0 1 0 0 18a10 10 0 1 1 0-18z'/></svg><h1>" T3("بلال", "Bilal", "Bilal") "</h1><h3>" T3("إعداد الواي فاي", "WLAN einrichten", "Wi-Fi setup") "</h3>"; // {c} = _bodyclass
// example of embedded logo, base64 encoded inline, No styling here
// Gemeinsamer Block der Startseite und der Seite nach dem Speichern: QR-Code zur App (Bild vom Portal) und je eine Karte pro System
#define WM_APP_BLOCK \
"<div class='qr'><img src='/qr.svg' alt='QR' onerror=\"this.parentNode.style.display='none'\"></div>" \
"<div class='os'><svg viewBox='0 0 24 24'><path fill='currentColor' d='M6 9h12v8a1 1 0 0 1-1 1h-1v3.2a1.2 1.2 0 0 1-2.4 0V18h-3.2v3.2a1.2 1.2 0 0 1-2.4 0V18H7a1 1 0 0 1-1-1V9zM3.8 9.4v5.2a1.1 1.1 0 0 0 2.2 0V9.4a1.1 1.1 0 0 0-2.2 0zM18 9.4v5.2a1.1 1.1 0 0 0 2.2 0V9.4a1.1 1.1 0 0 0-2.2 0zM6.2 8a5.8 5.8 0 0 1 11.6 0z'/><path fill='none' stroke='currentColor' stroke-width='1' stroke-linecap='round' d='M8.6 3.3 7.4 1.6M15.4 3.3l1.2-1.7'/></svg>" \
"<div><b>" T3("أندرويد", "Android", "Android") "</b><span>" T3("امسح رمز QR بكاميرا الهاتف لتنزيل تطبيق بلال. يجد التطبيق الساعة تلقائيًا في الشبكة المنزلية.", "QR-Code mit der Handykamera scannen und die Bilal-App laden. Die App findet die Uhr im Heimnetz von selbst.", "Scan the QR code with your phone camera to get the Bilal app. The app finds the clock on your home network by itself.") "</span></div></div>" \
"<div class='os'><svg viewBox='0 0 24 24'><path fill='currentColor' d='M16.4 12.6c0-2.3 1.9-3.4 2-3.5-1.1-1.6-2.8-1.8-3.4-1.8-1.4-.1-2.8.9-3.5.9s-1.8-.8-3-.8c-1.5 0-3 .9-3.800 2.300-1.600 2.800-.4 7 1.200 9.300.8 1.100 1.700 2.400 2.900 2.300 1.200 0 1.600-.7 3-.7s1.800.7 3 .7 2-1.100 2.800-2.200c.9-1.300 1.200-2.500 1.300-2.600-.1 0-2.500-1-2.500-3.900zM14.200 5.800c.600-.8 1.100-1.800 1-2.800-1 0-2.100.6-2.800 1.400-.6.700-1.100 1.700-1 2.700 1.100.1 2.100-.5 2.800-1.300z'/></svg>" \
"<div><b>" T3("آيفون وآيباد", "iPhone und iPad", "iPhone and iPad") "</b><span>" T3("افتح Safari واكتب azan-clock.local، ثم اضغط مشاركة ثم «إضافة إلى الشاشة الرئيسية».", "Safari öffnen, azan-clock.local eingeben, dann Teilen und „Zum Home-Bildschirm“ tippen.", "Open Safari, type azan-clock.local, then tap Share and “Add to Home Screen”.") "</span></div></div>" \
"<div class='os'><svg viewBox='0 0 24 24'><rect x='3' y='4' width='18' height='12' rx='1.6' fill='none' stroke='currentColor' stroke-width='1.6'/><path d='M8 20h8M12 16v4' stroke='currentColor' stroke-width='1.6' stroke-linecap='round'/></svg>" \
"<div><b>" T3("الحاسوب", "Computer", "Computer") "</b><span>" T3("افتح المتصفح واكتب azan-clock.local، ويُفضَّل حفظه في المفضلة.", "Browser öffnen und azan-clock.local eingeben, am besten als Lesezeichen speichern.", "Open the browser and type azan-clock.local, best saved as a bookmark.") "</span></div></div>"

const char HTTP_ROOT_MAIN[]        PROGMEM = "<p class='lead'>" T3("اختر شبكتك المنزلية وأدخل كلمة المرور، ثم تتصل الساعة تلقائيًا.", "Wähle dein WLAN zu Hause und gib das Passwort ein, dann verbindet sich die Uhr von selbst.", "Choose your home Wi-Fi and enter the password, then the clock connects by itself.") "</p>"
"<form action='/wifi' method='get'><button>" T3("اختيار شبكة الواي فاي", "WLAN auswählen", "Choose Wi-Fi") "</button></form>"
"<h3>" T3("تطبيق بلال", "Die Bilal-App", "The Bilal app") "</h3>" WM_APP_BLOCK;

const char * const HTTP_PORTAL_MENU[] PROGMEM = {
"<form action='/wifi'    method='get'><button>" T3("اختيار شبكة الواي فاي", "WLAN auswählen", "Choose Wi-Fi") "</button></form><br/>\n", // MENU_WIFI
"<form action='/0wifi'   method='get'><button>" T3("إدخال الشبكة يدويًا", "WLAN von Hand eingeben", "Enter Wi-Fi manually") "</button></form><br/>\n", // MENU_WIFINOSCAN
"<form action='/info'    method='get'><button>" T3("معلومات", "Info", "Info") "</button></form><br/>\n", // MENU_INFO
"<form action='/param'   method='get'><button>" T3("الإعداد", "Einstellungen", "Setup") "</button></form><br/>\n",//MENU_PARAM
"<form action='/close'   method='get'><button>" T3("إغلاق", "Schließen", "Close") "</button></form><br/>\n", // MENU_CLOSE
"<form action='/restart' method='get'><button>" T3("إعادة التشغيل", "Neu starten", "Restart") "</button></form><br/>\n",// MENU_RESTART
"<form action='/exit'    method='get'><button>" T3("خروج", "Beenden", "Exit") "</button></form><br/>\n",  // MENU_EXIT
"<form action='/erase'   method='get'><button class='D'>" T3("مسح", "Löschen", "Erase") "</button></form><br/>\n", // MENU_ERASE
"<form action='/update'  method='get'><button>تحديث</button></form><br/>\n",// MENU_UPDATE
"<hr><br/>" // MENU_SEP
};

// const char HTTP_PORTAL_OPTIONS[]   PROGMEM = strcat(HTTP_PORTAL_MENU[0] , HTTP_PORTAL_MENU[3] , HTTP_PORTAL_MENU[7]);
const char HTTP_PORTAL_OPTIONS[]   PROGMEM = "";
const char HTTP_ITEM_QI[]          PROGMEM = "<div role='img' aria-label='{r}%' title='{r}%' class='q q-{q} {i} {h}'></div>"; // rssi icons
const char HTTP_ITEM_QP[]          PROGMEM = "<div class='q {h}'>{r}%</div>"; // rssi percentage {h} = hidden showperc pref
const char HTTP_ITEM[]             PROGMEM = "<div class='net'><a href='#p' onclick='c(this)' data-ssid='{V}'>{v}</a>{qi}{qp}</div>"; // {q} = HTTP_ITEM_QI, {r} = HTTP_ITEM_QP
// const char HTTP_ITEM[]            PROGMEM = "<div><a href='#p' onclick='c(this)'>{v}</a> {R} {r}% {q} {e}</div>"; // test all tokens

const char HTTP_FORM_START[]       PROGMEM = "<form method='POST' action='{v}'>";
const char HTTP_FORM_WIFI[]        PROGMEM = "<label for='s'>" T3("اسم الشبكة", "WLAN-Name", "Wi-Fi name") "</label><input id='s' name='s' maxlength='32' autocorrect='off' autocapitalize='none' placeholder='{v}'><br/><label for='p'>" T3("كلمة المرور", "Passwort", "Password") "</label><input id='p' name='p' maxlength='64' type='password' placeholder='{p}'><input type='checkbox' id='showpass' onclick='f()'> <label for='showpass'>" T3("إظهار كلمة المرور", "Passwort zeigen", "Show password") "</label><br/>";
const char HTTP_FORM_WIFI_END[]    PROGMEM = "";
const char HTTP_FORM_STATIC_HEAD[] PROGMEM = "<hr><br/>";
const char HTTP_FORM_END[]         PROGMEM = "<br/><br/><button type='submit'>" T3("حفظ والاتصال", "Speichern und verbinden", "Save and connect") "</button></form>";
const char HTTP_FORM_LABEL[]       PROGMEM = "<label for='{i}'>{t}</label>";
const char HTTP_FORM_PARAM_HEAD[]  PROGMEM = "<hr><br/>";
const char HTTP_FORM_PARAM[]       PROGMEM = "<br/><input id='{i}' name='{n}' maxlength='{l}' value='{v}' {c}>\n"; // do not remove newline!

const char HTTP_SCAN_LINK[]        PROGMEM = "<br/><form action='/wifi?refresh=1' method='POST'><button name='refresh' value='1'>" T3("تحديث القائمة", "Liste aktualisieren", "Refresh list") "</button></form>";
const char HTTP_SAVED[]            PROGMEM = "<div class='msg'>" T3("تم حفظ البيانات<br/>تحاول الساعة الآن الاتصال بالشبكة.<br/>إذا فشل الاتصال، اتصل مجددًا بشبكة Bilal-Setup وحاول مرة أخرى.", "Gespeichert<br/>Die Uhr verbindet sich jetzt mit dem WLAN.<br/>Klappt es nicht, wieder mit Bilal-Setup verbinden und es noch einmal versuchen.", "Saved<br/>The clock is now connecting to the Wi-Fi.<br/>If it fails, connect to Bilal-Setup again and try once more.") "</div>"
"<h3>" T3("بعد نجاح الاتصال", "Wenn die Verbindung steht", "Once connected") "</h3><p class='lead'>" T3("أعد هاتفك إلى شبكتك المنزلية. ستنتقل هذه الصفحة تلقائيًا إلى بلال، أو اضغط هنا:", "Handy wieder mit deinem WLAN zu Hause verbinden. Diese Seite wechselt dann von selbst zu Bilal, oder hier tippen:", "Switch your phone back to your home Wi-Fi. This page then opens Bilal by itself, or tap here:") "</p>"
"<a class='btn' href='http://azan-clock.local/'>" T3("فتح صفحة بلال", "Bilal öffnen", "Open Bilal") "</a><p class='lead ltr'>http://azan-clock.local</p>"
WM_APP_BLOCK
"<script>var u='http://azan-clock.local/';function p(){fetch(u+'api/status',{mode:'no-cors'}).then(function(){location.href=u}).catch(function(){setTimeout(p,3000)})}setTimeout(p,8000)</script>";
const char HTTP_PARAMSAVED[]       PROGMEM = "<div class='msg S'>" T3("تم الحفظ", "Gespeichert", "Saved") "<br/></div>";
const char HTTP_END[]              PROGMEM = "</div></body></html>";
const char HTTP_ERASEBTN[]         PROGMEM = "<br/><form action='/erase' method='get'><button class='D'>" T3("مسح إعدادات الواي فاي", "WLAN-Daten löschen", "Erase Wi-Fi settings") "</button></form>";
const char HTTP_UPDATEBTN[]        PROGMEM = "<br/><form action='/update' method='get'><button>" T3("تحديث", "Update", "Update") "</button></form>";
const char HTTP_BACKBTN[]          PROGMEM = "<hr><br/><form action='/' method='get'><button>" T3("رجوع", "Zurück", "Back") "</button></form>";

const char HTTP_STATUS_ON[]        PROGMEM = "<div class='msg S'><strong>" T3("متصل", "Verbunden", "Connected") "</strong> " T3("بـ", "mit", "to") " {v}<br/><em><small>" T3("العنوان", "Adresse", "Address") " {i}</small></em></div>";
const char HTTP_STATUS_OFF[]       PROGMEM = "<div class='msg {c}'><strong>" T3("غير متصل", "Nicht verbunden", "Not connected") "</strong> " T3("بـ", "mit", "to") " {v}{r}</div>"; // {c=class} {v=ssid} {r=status_off}
const char HTTP_STATUS_OFFPW[]     PROGMEM = "<br/>" T3("كلمة المرور غير صحيحة", "Passwort falsch", "Wrong password"); // STATION_WRONG_PASSWORD,  no eps32
const char HTTP_STATUS_OFFNOAP[]   PROGMEM = "<br/>" T3("الشبكة غير موجودة", "WLAN nicht gefunden", "Wi-Fi not found");   // WL_NO_SSID_AVAIL
const char HTTP_STATUS_OFFFAIL[]   PROGMEM = "<br/>" T3("تعذّر الاتصال", "Verbindung fehlgeschlagen", "Could not connect"); // WL_CONNECT_FAILED
const char HTTP_STATUS_NONE[]      PROGMEM = "<div class='msg'>" T3("لم يتم اختيار شبكة بعد", "Noch kein WLAN gewählt", "No Wi-Fi chosen yet") "</div>";
const char HTTP_BR[]               PROGMEM = "<br/>";

const char HTTP_STYLE[]            PROGMEM = "<style>"
".L{font-style:normal;display:none}html.ar .L.ar,html.de .L.de,html.en .L.en{display:inline}"
".lg{display:flex;justify-content:center;gap:6px;margin:0 0 6px;padding:0}.lg a{padding:6px 12px;border-radius:999px;border:1px solid #3a3224;color:#c4baa6;font-weight:400;font-size:.9em;cursor:pointer}"
"html.ar .lg a.ar,html.de .lg a.de,html.en .lg a.en{border-color:#d4af6a;color:#ecd8a6;background:rgba(212,175,106,.14)}"
"[dir=ltr] .wrap{text-align:left}[dir=ltr] .msg{border-right-width:1px;border-right-color:#3a3224;border-left-width:4px;border-left-color:#d4af6a}[dir=ltr] .q{float:right;text-align:right}"
// Design wie Uhr und App: dunkel, Gold, von rechts nach links
"body{margin:0;min-height:100vh;background:#070707;color:#f8f4ea;text-align:center;font-family:'Segoe UI',system-ui,Tahoma,sans-serif;font-size:16px;"
"background-image:radial-gradient(ellipse at top,#1b160c 0%,#070707 70%)}"
"div,input,select{padding:6px;font-size:1em;margin:6px 0;box-sizing:border-box}"
"input,button,select,.msg{border-radius:12px;width:100%}input[type=radio],input[type=checkbox]{width:auto;accent-color:#d4af6a}"
"input{background:#12110f;color:#f8f4ea;border:1px solid #3a3224;padding:12px}input:focus{outline:none;border-color:#d4af6a}"
"label{color:#c4baa6;font-size:.9em}"
"button,input[type='button'],input[type='submit']{cursor:pointer;border:0;background-color:#d4af6a;color:#17140e;font-weight:600;line-height:2.8rem;font-size:1.1rem;width:100%}"
"input[type='file']{border:1px solid #d4af6a}"
".wrap{text-align:right;display:inline-block;min-width:260px;max-width:440px;width:100%;padding:24px 18px}"
"h1{color:#ecd8a6;font-weight:600;font-size:1.6em;margin:6px 0}h3{color:#c4baa6;font-weight:400;margin:0 0 10px}"
".emb{width:72px;height:72px;display:block;margin:8px auto 4px}.lead{color:#c4baa6;line-height:1.7}"
"h1,h3,.lead{text-align:center}"
".net{display:flex;align-items:center;justify-content:space-between;background:#12110f;border:1px solid #3a3224;border-radius:12px;padding:12px 14px;margin:8px 0}"
".net a{flex:1}.net:active{border-color:#d4af6a}.net .q{float:none}"
"button[name=refresh],form[action='/'] button{background:none;color:#ecd8a6;border:1px solid rgba(212,175,106,.45)}"
"form{margin-top:14px}hr{border:0;border-top:1px solid #3a3224}"
// links
"a{color:#f8f4ea;font-weight:600;text-decoration:none}a:hover{color:#ecd8a6}"
// quality icons
".q{height:16px;margin:0;padding:0 5px;text-align:left;min-width:38px;float:left;filter:invert(1);opacity:.85}.q.q-0:after{background-position-x:0}.q.q-1:after{background-position-x:-16px}.q.q-2:after{background-position-x:-32px}.q.q-3:after{background-position-x:-48px}.q.q-4:after{background-position-x:-64px}.q.l:before{background-position-x:-80px;padding-right:5px}.ql .q{float:left}.q:after,.q:before{content:'';width:16px;height:16px;display:inline-block;background-repeat:no-repeat;background-position: 16px 0;"
"background-image:url('data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAGAAAAAQCAMAAADeZIrLAAAAJFBMVEX///8AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAADHJj5lAAAAC3RSTlMAIjN3iJmqu8zd7vF8pzcAAABsSURBVHja7Y1BCsAwCASNSVo3/v+/BUEiXnIoXkoX5jAQMxTHzK9cVSnvDxwD8bFx8PhZ9q8FmghXBhqA1faxk92PsxvRc2CCCFdhQCbRkLoAQ3q/wWUBqG35ZxtVzW4Ed6LngPyBU2CobdIDQ5oPWI5nCUwAAAAASUVORK5CYII=');}"
// icons @2x media query (32px rescaled)
"@media (-webkit-min-device-pixel-ratio: 2),(min-resolution: 192dpi){.q:before,.q:after {"
"background-image:url('data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAALwAAAAgCAMAAACfM+KhAAAALVBMVEX///8AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAADAOrOgAAAADnRSTlMAESIzRGZ3iJmqu8zd7gKjCLQAAACmSURBVHgB7dDBCoMwEEXRmKlVY3L//3NLhyzqIqSUggy8uxnhCR5Mo8xLt+14aZ7wwgsvvPA/ofv9+44334UXXngvb6XsFhO/VoC2RsSv9J7x8BnYLW+AjT56ud/uePMdb7IP8Bsc/e7h8Cfk912ghsNXWPpDC4hvN+D1560A1QPORyh84VKLjjdvfPFm++i9EWq0348XXnjhhT+4dIbCW+WjZim9AKk4UZMnnCEuAAAAAElFTkSuQmCC');"
"background-size: 95px 16px;}}"
// msg callouts
".msg{padding:16px;margin:16px 0;border:1px solid #3a3224;border-right-width:4px;border-right-color:#d4af6a;background:#12110f;color:#f8f4ea}.msg h4{margin-top:0;margin-bottom:5px}.msg.P{border-right-color:#d4af6a}.msg.P h4{color:#d4af6a}.msg.D{border-right-color:#e0705f}.msg.D h4{color:#e0705f}.msg.S{border-right-color:#5fbf8a}.msg.S h4{color: #5cb85c}"
// lists
"dt{font-weight:bold}dd{margin:0;padding:0 0 0.5em 0;min-height:12px}"
"td{vertical-align: top;}"
".btn{display:block;text-align:center;border-radius:12px;background:linear-gradient(180deg,#e0c07c,#bf9a52);color:#17140e;padding:14px;margin:12px 0;font-weight:600}.btn.ghost{background:none;color:#ecd8a6;border:1px solid rgba(212,175,106,.45)}"
".qr svg,.qr img{width:210px;height:210px;display:block;margin:12px auto;border-radius:12px;background:#fff}"
".os{display:flex;gap:14px;align-items:flex-start;background:#12110f;border:1px solid rgba(212,175,106,.18);border-radius:14px;padding:14px;margin:10px 0}"
".os>svg{width:34px;height:34px;flex:none;color:#d4af6a}.os b{display:block;color:#ecd8a6;margin-bottom:4px}.os span{color:#c4baa6;font-size:.92em;line-height:1.6}"
".ltr{direction:ltr}"
".h{display:none}"
"button{transition: 0s opacity;transition-delay: 3s;transition-duration: 0s;cursor: pointer}"
"button.D{background-color:#e0705f}"
"button:active{opacity:50% !important;cursor:wait;transition-delay: 0s}"
// invert
"body.invert,body.invert a,body.invert h1 {background-color:#060606;color:#fff;}"
"body.invert .msg{color:#fff;background-color:#282828;border-top:1px solid #555;border-right:1px solid #555;border-bottom:1px solid #555;}"
"body.invert .q[role=img]{-webkit-filter:invert(1);filter:invert(1);}"
":disabled {opacity: 0.5;}"
"</style>";

#ifndef WM_NOHELP
const char HTTP_HELP[]             PROGMEM =
 "<br/><h3>Available pages</h3><hr>"
 "<table class='table'>"
 "<thead><tr><th>Page</th><th>Function</th></tr></thead><tbody>"
 "<tr><td><a href='/'>/</a></td>"
 "<td>Menu page.</td></tr>"
 "<tr><td><a href='/wifi'>/wifi</a></td>"
 "<td>Show WiFi scan results and enter WiFi configuration.(/0wifi noscan)</td></tr>"
 "<tr><td><a href='/wifisave'>/wifisave</a></td>"
 "<td>Save WiFi configuration information and configure device. Needs variables supplied.</td></tr>"
 "<tr><td><a href='/param'>/param</a></td>"
 "<td>Parameter page</td></tr>"
 "<tr><td><a href='/info'>/info</a></td>"
 "<td>Information page</td></tr>"
 "<tr><td><a href='/u'>/u</a></td>"
 "<td>OTA Update</td></tr>"
 "<tr><td><a href='/close'>/close</a></td>"
 "<td>Close the captiveportal popup, config portal will remain active</td></tr>"
 "<tr><td>/exit</td>"
 "<td>Exit Config portal, config portal will close</td></tr>"
 "<tr><td>/restart</td>"
 "<td>Reboot the device</td></tr>"
 "<tr><td>/erase</td>"
 "<td>Erase WiFi configuration and reboot device. Device will not reconnect to a network until new WiFi configuration data is entered.</td></tr>"
 "</table>"
 "<p/>Github <a href='https://github.com/tzapu/WiFiManager'>https://github.com/tzapu/WiFiManager</a>.";
#else
const char HTTP_HELP[]             PROGMEM = "";
#endif

const char HTTP_UPDATE[] PROGMEM = "Upload new firmware<br/><form method='POST' action='u' enctype='multipart/form-data' onchange=\"(function(el){document.getElementById('uploadbin').style.display = el.value=='' ? 'none' : 'initial';})(this)\"><input type='file' name='update' accept='.bin,application/octet-stream'><button id='uploadbin' type='submit' class='h D'>تحديث</button></form><small><a href='http://192.168.4.1/update' target='_blank'>* May not function inside captive portal, open in browser http://192.168.4.1</a><small>";
const char HTTP_UPDATE_FAIL[] PROGMEM = "<div class='msg D'><strong>Update failed!</strong><Br/>Reboot device and try again</div>";
const char HTTP_UPDATE_SUCCESS[] PROGMEM = "<div class='msg S'><strong>Update successful.  </strong> <br/> Device rebooting now...</div>";

#ifdef WM_JSTEST
const char HTTP_JS[] PROGMEM =
"<script>function postAjax(url, data, success) {"
"    var params = typeof data == 'string' ? data : Object.keys(data).map("
"            function(k){ return encodeURIComponent(k) + '=' + encodeURIComponent(data[k]) }"
"        ).join('&');"
"    var xhr = window.XMLHttpRequest ? new XMLHttpRequest() : new ActiveXObject(\"Microsoft.XMLHTTP\");"
"    xhr.open('POST', url);"
"    xhr.onreadystatechange = function() {"
"        if (xhr.readyState>3 && xhr.status==200) { success(xhr.responseText); }"
"    };"
"    xhr.setRequestHeader('X-Requested-With', 'XMLHttpRequest');"
"    xhr.setRequestHeader('Content-Type', 'application/x-www-form-urlencoded');"
"    xhr.send(params);"
"    return xhr;}"
"postAjax('/status', 'p1=1&p2=Hello+World', function(data){ console.log(data); });"
"postAjax('/status', { p1: 1, p2: 'Hello World' }, function(data){ console.log(data); });"
"</script>";
#endif

// Info html
// @todo remove html elements from progmem, repetetive strings
#ifdef ESP32
	const char HTTP_INFO_esphead[]    PROGMEM = "<h3>esp32</h3><hr><dl>";
	const char HTTP_INFO_chiprev[]    PROGMEM = "<dt>Chip rev</dt><dd>{1}</dd>";
  	const char HTTP_INFO_lastreset[]  PROGMEM = "<dt>Last reset reason</dt><dd>CPU0: {1}<br/>CPU1: {2}</dd>";
  	const char HTTP_INFO_aphost[]     PROGMEM = "<dt>Access point hostname</dt><dd>{1}</dd>";
    const char HTTP_INFO_psrsize[]    PROGMEM = "<dt>PSRAM Size</dt><dd>{1} bytes</dd>";
	const char HTTP_INFO_temp[]       PROGMEM = "<dt>Temperature</dt><dd>{1} C&deg; / {2} F&deg;</dd>";
    const char HTTP_INFO_hall[]       PROGMEM = "<dt>Hall</dt><dd>{1}</dd>";
#else
	const char HTTP_INFO_esphead[]    PROGMEM = "<h3>esp8266</h3><hr><dl>";
	const char HTTP_INFO_fchipid[]    PROGMEM = "<dt>Flash chip ID</dt><dd>{1}</dd>";
	const char HTTP_INFO_corever[]    PROGMEM = "<dt>Core version</dt><dd>{1}</dd>";
	const char HTTP_INFO_bootver[]    PROGMEM = "<dt>Boot version</dt><dd>{1}</dd>";
	const char HTTP_INFO_lastreset[]  PROGMEM = "<dt>Last reset reason</dt><dd>{1}</dd>";
	const char HTTP_INFO_flashsize[]  PROGMEM = "<dt>Real flash size</dt><dd>{1} bytes</dd>";
#endif

const char HTTP_INFO_memsmeter[]  PROGMEM = "<br/><progress value='{1}' max='{2}'></progress></dd>";
const char HTTP_INFO_memsketch[]  PROGMEM = "<dt>Memory - Sketch size</dt><dd>Used / Total bytes<br/>{1} / {2}";
const char HTTP_INFO_freeheap[]   PROGMEM = "<dt>Memory - Free heap</dt><dd>{1} bytes available</dd>";
const char HTTP_INFO_wifihead[]   PROGMEM = "<br/><h3>WiFi</h3><hr>";
const char HTTP_INFO_uptime[]     PROGMEM = "<dt>Uptime</dt><dd>{1} mins {2} secs</dd>";
const char HTTP_INFO_chipid[]     PROGMEM = "<dt>Chip ID</dt><dd>{1}</dd>";
const char HTTP_INFO_idesize[]    PROGMEM = "<dt>Flash size</dt><dd>{1} bytes</dd>";
const char HTTP_INFO_sdkver[]     PROGMEM = "<dt>SDK version</dt><dd>{1}</dd>";
const char HTTP_INFO_cpufreq[]    PROGMEM = "<dt>CPU frequency</dt><dd>{1}MHz</dd>";
const char HTTP_INFO_apip[]       PROGMEM = "<dt>Access point IP</dt><dd>{1}</dd>";
const char HTTP_INFO_apmac[]      PROGMEM = "<dt>Access point MAC</dt><dd>{1}</dd>";
const char HTTP_INFO_apssid[]     PROGMEM = "<dt>Access point SSID</dt><dd>{1}</dd>";
const char HTTP_INFO_apbssid[]    PROGMEM = "<dt>BSSID</dt><dd>{1}</dd>";
const char HTTP_INFO_stassid[]    PROGMEM = "<dt>Station SSID</dt><dd>{1}</dd>";
const char HTTP_INFO_staip[]      PROGMEM = "<dt>Station IP</dt><dd>{1}</dd>";
const char HTTP_INFO_stagw[]      PROGMEM = "<dt>Station gateway</dt><dd>{1}</dd>";
const char HTTP_INFO_stasub[]     PROGMEM = "<dt>Station subnet</dt><dd>{1}</dd>";
const char HTTP_INFO_dnss[]       PROGMEM = "<dt>DNS Server</dt><dd>{1}</dd>";
const char HTTP_INFO_host[]       PROGMEM = "<dt>Hostname</dt><dd>{1}</dd>";
const char HTTP_INFO_stamac[]     PROGMEM = "<dt>Station MAC</dt><dd>{1}</dd>";
const char HTTP_INFO_conx[]       PROGMEM = "<dt>Connected</dt><dd>{1}</dd>";
const char HTTP_INFO_autoconx[]   PROGMEM = "<dt>Autoconnect</dt><dd>{1}</dd>";

const char HTTP_INFO_aboutver[]     PROGMEM = "<dt>WiFiManager</dt><dd>{1}</dd>";
const char HTTP_INFO_aboutarduino[] PROGMEM = "<dt>Arduino</dt><dd>{1}</dd>";
const char HTTP_INFO_aboutsdk[]     PROGMEM = "<dt>ESP-SDK/IDF</dt><dd>{1}</dd>";
const char HTTP_INFO_aboutdate[]    PROGMEM = "<dt>Build date</dt><dd>{1}</dd>";

const char S_brand[]              PROGMEM = "WiFiManager";
const char S_debugPrefix[]        PROGMEM = "*wm:";
const char S_y[]                  PROGMEM = "Yes";
const char S_n[]                  PROGMEM = "No";
const char S_enable[]             PROGMEM = "Enabled";
const char S_disable[]            PROGMEM = "Disabled";
const char S_GET[]                PROGMEM = "GET";
const char S_POST[]               PROGMEM = "POST";
const char S_NA[]                 PROGMEM = "Unknown";
const char S_passph[]             PROGMEM = "********";
const char S_titlewifisaved[]     PROGMEM = "Credentials saved";
const char S_titlewifisettings[]  PROGMEM = "Settings saved";
const char S_titlewifi[]          PROGMEM = "Config ESP";
const char S_titleinfo[]          PROGMEM = "Info";
const char S_titleparam[]         PROGMEM = "Setup";
const char S_titleparamsaved[]    PROGMEM = "Setup saved";
const char S_titleexit[]          PROGMEM = "Exit";
const char S_titlereset[]         PROGMEM = "Reset";
const char S_titleerase[]         PROGMEM = "Erase";
const char S_titleclose[]         PROGMEM = "Close";
const char S_options[]            PROGMEM = "options";
const char S_nonetworks[]         PROGMEM = "No networks found. Refresh to scan again.";
const char S_staticip[]           PROGMEM = "Static IP";
const char S_staticgw[]           PROGMEM = "Static gateway";
const char S_staticdns[]          PROGMEM = "Static DNS";
const char S_subnet[]             PROGMEM = "Subnet";
const char S_exiting[]            PROGMEM = "Exiting";
const char S_resetting[]          PROGMEM = "Module will reset in a few seconds.";
const char S_closing[]            PROGMEM = "You can close the page, portal will continue to run";
const char S_error[]              PROGMEM = "An error occured";
const char S_notfound[]           PROGMEM = "File not found\n\n";
const char S_uri[]                PROGMEM = "URI: ";
const char S_method[]             PROGMEM = "\nMethod: ";
const char S_args[]               PROGMEM = "\nArguments: ";
const char S_parampre[]           PROGMEM = "param_";

// debug strings
const char D_HR[]                 PROGMEM = "--------------------";


// softap ssid default prefix
#ifdef ESP8266
    const char S_ssidpre[]        PROGMEM = "ESP";
#elif defined(ESP32)
    const char S_ssidpre[]        PROGMEM = "ESP32";
#else
    const char S_ssidpre[]        PROGMEM = "WM";
#endif

// END WIFI_MANAGER_OVERRIDE_STRINGS
#endif

#endif
