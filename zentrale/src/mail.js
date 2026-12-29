// E-Mails von Bilal, alle im selben Schwarz-Gold wie die Webseite:
//   thanksMail  Bestätigung an den Kunden          (ar/de/en)
//   offerMail   Antwort mit Preis, WhatsApp, Bezahlen (ar/de/en)
//   orderMail   Bestätigung der Bestellung mit Bezahlen (ar/de/en)
//   ownerMail, ownerOrderMail   Benachrichtigungen an dich
// Versand an Kunden: über Gmail (GMAIL_USER + GMAIL_APP_PASSWORD) oder Resend mit eigener Domain (MAIL_FROM).
// Die Testadresse onboarding@resend.dev stellt nur an das eigene Resend-Konto zu, also nur Benachrichtigungen an dich.
import { connect } from 'cloudflare:sockets';

const SITE = 'https://faresbadawi.github.io/adhan-wecker/bilal/';
const WA = 'https://wa.me/4915780822788';
export const mailLang = l => (['ar', 'de', 'en'].includes(l) ? l : 'de');
const esc = v => String(v ?? '').replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));

const T = {
  de: { tag: 'Die smarte Azan-Uhr', hi: n => n ? `Hallo ${n},` : 'Hallo,', sign: 'Herzliche Grüße', name: 'Fares', site: 'Webseite', imprint: 'Impressum',
    ok: { subject: 'Deine Anfrage ist da · Bilal', title: 'Vielen Dank für dein Interesse an Bilal.', body: 'Deine Anfrage ist angekommen. Ich melde mich so bald wie möglich persönlich bei dir.', wa: 'Wenn du nicht warten möchtest, schreib mir einfach auf WhatsApp.', btn: 'Auf WhatsApp schreiben', msg: 'Hallo, ich habe auf der Webseite wegen Bilal angefragt.' },
    of: { subject: 'Dein Bilal: Preis und Bestellung', title: 'Vielen Dank für dein Interesse an Bilal.', body: 'Wenn du einen Bilal haben möchtest, kannst du ihn hier gerne bestellen.', price: 'Preis', ship: { extra: c => c ? `plus ${c} Versand mit DHL, bis zu dir nach Hause` : 'zuzüglich Versand mit DHL', incl: () => 'Versand mit DHL inklusive', none: () => '' }, get: 'Das bekommst du', items: ['Bilal in Schwarz & Gold oder Weiß & Gold', 'Ein passendes USB-Kabel', 'Auf Wunsch eine persönliche Widmung, für jemanden, der dir am Herzen liegt'], how: 'So bestellst du',
      steps: ['Wähle auf der Bestellseite deine Farbe, die Adresse und, wenn du möchtest, eine Widmung.', 'Bezahle, wie es dir am liebsten ist: mit Karte, Google Pay, PayPal oder Überweisung.', 'Dann mache ich deinen Bilal fertig und schicke ihn dir.'], btn: 'Auf WhatsApp schreiben', msg: 'Hallo, ich möchte einen Bilal bestellen. Farbe: ', order: 'Bilal bestellen', or: 'Lieber persönlich? Schreib mir auf WhatsApp.', pay: 'So kannst du bezahlen', sumShip: 'Versand', total: 'Gesamt', ref: 'Zweck', scan: 'Mit deiner Banking-App scannen', bankH: 'Per Überweisung', card: 'Mit Kreditkarte, Google Pay und mehr:', cardBtn: 'Über Revolut bezahlen', pp: 'Oder mit PayPal:', ppBtn: 'Mit PayPal bezahlen', bank: 'Oder per Überweisung:', holder: 'Empfänger', reply: 'Du hast noch Fragen? Antworte einfach auf diese E-Mail.' },
    od: { subject: 'Deine Bestellung ist da · Bilal', title: 'Danke, deine Bestellung ist da.', body: 'Ich schaue mir alles an und melde mich persönlich bei dir.', sum: 'Deine Angaben', color: 'Farbe', colors: { schwarz: 'Schwarz & Gold', weiss: 'Weiß & Gold' }, ded: 'Widmung', no: 'ohne', to: 'Lieferung', pick: 'Persönliche Übergabe in Braunschweig', change: 'Angaben ändern' } },
  en: { tag: 'The smart Azan clock', hi: n => n ? `Hello ${n},` : 'Hello,', sign: 'Kind regards', name: 'Fares', site: 'Website', imprint: 'Imprint',
    ok: { subject: 'Your request has arrived · Bilal', title: 'Thank you for your interest in Bilal.', body: 'Your request has arrived. I will get back to you personally as soon as possible.', wa: 'If you would rather not wait, just message me on WhatsApp.', btn: 'Message on WhatsApp', msg: 'Hello, I sent a request about Bilal on the website.' },
    of: { subject: 'Your Bilal: price and order', title: 'Thank you for your interest in Bilal.', body: 'If you would like to have a Bilal, you are welcome to order it here.', price: 'Price', ship: { extra: c => c ? `plus ${c} shipping with DHL, right to your door` : 'plus shipping with DHL', incl: () => 'DHL shipping included', none: () => '' }, get: 'What you get', items: ['Bilal in Black & Gold or White & Gold', 'A matching USB cable', 'A personal dedication if you like, for someone close to your heart'], how: 'How to order',
      steps: ['On the order page, choose your colour, the address and, if you like, a dedication.', 'Pay the way you like best: card, Google Pay, PayPal or bank transfer.', 'Then I prepare your Bilal and send it to you.'], btn: 'Message on WhatsApp', msg: 'Hello, I would like to order a Bilal. Colour: ', order: 'Order Bilal', or: 'Prefer to talk? Message me on WhatsApp.', pay: 'How you can pay', sumShip: 'Shipping', total: 'Total', ref: 'Reference', scan: 'Scan with your banking app', bankH: 'By bank transfer', card: 'By credit card, Google Pay and more:', cardBtn: 'Pay via Revolut', pp: 'Or with PayPal:', ppBtn: 'Pay with PayPal', bank: 'Or by bank transfer:', holder: 'Recipient', reply: 'Any questions? Just reply to this email.' },
    od: { subject: 'Your order has arrived · Bilal', title: 'Thank you, your order has arrived.', body: 'I will go through everything and get back to you personally.', sum: 'Your details', color: 'Colour', colors: { schwarz: 'Black & Gold', weiss: 'White & Gold' }, ded: 'Dedication', no: 'none', to: 'Delivery', pick: 'Personal handover in Braunschweig', change: 'Change details' } },
  ar: { tag: 'ساعة الأذان الذكية', hi: n => n ? `السلام عليكم ${n}،` : 'السلام عليكم،', sign: 'مع خالص التحية', name: 'فارس', site: 'الموقع', imprint: 'بيانات الناشر',
    ok: { subject: 'وصلنا طلبك · بلال', title: 'شكرا لاهتمامك ببلال.', body: 'وصلني طلبك، وسأتواصل معك شخصيا في أقرب وقت ممكن.', wa: 'وإن أحببت ألا تنتظر، فراسلني مباشرة على واتساب.', btn: 'راسلني على واتساب', msg: 'السلام عليكم، أرسلت طلبا عبر الموقع بخصوص بلال.' },
    of: { subject: 'بلال: السعر وطريقة الطلب', title: 'شكرا لاهتمامك ببلال.', body: 'إن أحببت أن يكون لديك بلال، فيمكنك طلبه من هنا بكل سرور.', price: 'السعر', ship: { extra: c => c ? `يضاف إليه \u2066${c}\u2069 للشحن مع DHL حتى باب بيتك` : 'لا يشمل تكاليف الشحن مع DHL', incl: () => 'يشمل الشحن مع DHL', none: () => '' }, get: 'ماذا تحصل عليه', items: ['بلال بالأسود والذهبي أو بالأبيض والذهبي', 'كابل USB مناسب', 'مع إهداء شخصي إن أحببت، لشخص عزيز على قلبك'], how: 'طريقة الطلب',
      steps: ['اختر في صفحة الطلب اللون والعنوان، وأضف إهداء إن أحببت.', 'ادفع بالطريقة التي تناسبك: بالبطاقة أو Google Pay أو PayPal أو بتحويل بنكي.', 'ثم أجهز لك بلال وأرسله إليك.'], btn: 'راسلني على واتساب', msg: 'السلام عليكم، أرغب في طلب بلال. اللون: ', order: 'اطلب بلال', or: 'هل تفضل التواصل المباشر؟ راسلني على واتساب.', pay: 'طرق الدفع', sumShip: 'الشحن', total: 'المجموع', ref: 'الغرض', scan: 'امسح الرمز بتطبيق البنك', bankH: 'بتحويل بنكي', card: 'بالبطاقة الائتمانية أو Google Pay وغيرها:', cardBtn: 'ادفع عبر Revolut', pp: 'أو عبر PayPal:', ppBtn: 'ادفع عبر PayPal', bank: 'أو بتحويل بنكي:', holder: 'المستلم', reply: 'هل لديك سؤال؟ يكفي أن ترد على هذه الرسالة.' },
    od: { subject: 'وصل طلبك · بلال', title: 'شكرا لك، وصل طلبك.', body: 'سأراجع كل شيء وأتواصل معك شخصيا.', sum: 'بيانات طلبك', color: 'اللون', colors: { schwarz: 'أسود وذهبي', weiss: 'أبيض وذهبي' }, ded: 'الإهداء', no: 'بدون', to: 'التوصيل', pick: 'تسليم شخصي في براونشفايغ', change: 'تعديل البيانات' } },
};
// Kurze Texte der E-Mails
const N = {
  de: { thanks: ['Danke, {n}', 'Danke'], oBody: 'Deine Bestellung ist da. Ich melde mich persönlich bei dir.', order: 'Deine Bestellung', ship: 'Versand mit DHL', total: 'Gesamt', ded: 'Deine Widmung', to: 'Lieferung', change: 'Etwas ändern', payNow: 'Jetzt bezahlen', ways: 'Karte, Google Pay, PayPal oder Überweisung', scan: 'Oder mit der Banking-App scannen', ref: 'Zweck', ask: 'Fragen? Antworte einfach auf diese E-Mail.', next: 'Auf der nächsten Seite wählst du Farbe, Adresse und Widmung. Eine Überweisung geht auch.' },
  en: { thanks: ['Thank you, {n}', 'Thank you'], oBody: 'Your order has arrived. I will get back to you personally.', order: 'Your order', ship: 'DHL shipping', total: 'Total', ded: 'Your dedication', to: 'Delivery', change: 'Change something', payNow: 'Pay now', ways: 'Card, Google Pay, PayPal or bank transfer', scan: 'Or scan with your banking app', ref: 'Reference', ask: 'Any questions? Just reply to this email.', next: 'On the next page you choose colour, address and dedication. Bank transfer works too.' },
  ar: { thanks: ['شكرا لك، {n}', 'شكرا لك'], oBody: 'وصل طلبك، وسأتواصل معك شخصيا.', order: 'طلبك', ship: 'الشحن مع DHL', total: 'المجموع', ded: 'إهداؤك', to: 'التوصيل', change: 'تعديل البيانات', payNow: 'ادفع الآن', ways: 'بالبطاقة أو Google Pay أو PayPal أو بتحويل بنكي', scan: 'أو امسح الرمز بتطبيق البنك', ref: 'الغرض', ask: 'هل لديك سؤال؟ يكفي أن ترد على هذه الرسالة.', next: 'في الصفحة التالية تختار اللون والعنوان والإهداء. ويمكنك الدفع بتحويل بنكي أيضا.' },
};
const wa = msg => WA + '?text=' + encodeURIComponent(msg);

// Rahmen aller E-Mails. Eine E-Mail, zwei Ansichten: Am Handy füllt sie den Bildschirm (großes Bild, eine Spalte, ein Knopf),
// am PC ist sie eine breite Karte mit zwei Spalten. .p = nur PC, .h = nur Handy. Programme ohne @media zeigen die PC-Ansicht, deren Spalten von selbst umbrechen.
const FONT = "font-family:'Google Sans','Segoe UI',Roboto,'Helvetica Neue',Helvetica,Arial,sans-serif;";
const CSS = '@media (max-width:640px){.a{padding:0!important}.k{border:0!important;border-radius:0!important}.c{max-width:100%!important}.i{padding:4px 13px 20px!important}.p{display:none!important;max-height:0!important}.h{display:block!important;max-height:none!important}.t{font-size:27px!important}.s{font-size:16px!important}}';
function shell(lang, preview, inner, { image = 'beide', foot = true } = {}) {
  const t = T[lang], ar = lang === 'ar', small = 'color:#a8977f;text-decoration:none', pic = (n, w, h, cls, hide) => `<img class="${cls}" src="${SITE}assets/img/${n}.jpg" width="${w}" alt="بلال · BILAL" style="display:${hide ? 'none' : 'block'};width:100%;height:auto;border:0;color:#e8c27a;font-size:30px;line-height:2;text-align:center">`;
  return `<!doctype html><html lang="${lang}" dir="${ar ? 'rtl' : 'ltr'}"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="color-scheme" content="dark"><meta name="supported-color-schemes" content="dark"><style>${CSS}</style></head>
<body style="margin:0;padding:0;background:#040607"><div style="display:none;max-height:0;overflow:hidden">${esc(preview)}</div>
<table role="presentation" width="100%" cellpadding="0" cellspacing="0" bgcolor="#040607" style="background:#040607"><tr><td class="a" align="center" style="padding:24px 8px">
<table class="k" role="presentation" width="760" cellpadding="0" cellspacing="0" bgcolor="#0b0a09" style="width:100%;max-width:760px;background:#0b0a09;border:1px solid #3a2f1c;border-radius:20px;overflow:hidden">
<tr><td><a href="${SITE}" style="text-decoration:none">${image ? pic('mail-breit-' + lang, 758, 0, 'p') + `<!--[if !mso]><!-->${pic(`mail-hoch-${image}-${lang}`, 390, 0, 'h', 1)}<!--<![endif]-->` : pic('mail-schmal', 758, 0, '')}</a></td></tr>
<tr><td class="i" dir="${ar ? 'rtl' : 'ltr'}" style="padding:14px 21px 22px;${FONT}color:#fff4e6">${inner}</td></tr>
${foot ? `<tr><td align="center" style="padding:18px 20px 22px;border-top:1px solid #241d13;${FONT}font-size:13px;line-height:1.9;color:#7d6f5c"><span style="font-size:16px;line-height:1.6;color:#c9b8a3">${t.sign}${ar ? '،' : ','}</span><br><img src="${SITE}assets/img/name-${ar ? 'ar' : 'de'}.png" width="152" height="68" alt="${t.name}" style="display:inline-block;width:152px;height:68px;border:0;color:#e8c27a;font-size:24px;margin:2px 0 6px"><br>${N[lang].ask}<br><a href="${WA}" style="${small}"><span dir="ltr">+49 157 808 22788</span></a> &nbsp; <a href="${SITE}" style="${small}">${t.site}</a> &nbsp; <a href="${SITE}rechtliches.html#impressum" style="${small}">${t.imprint}</a></td></tr>` : ''}
</table></td></tr></table></body></html>`;
}
const head = (title, sub) => `<div style="text-align:center;padding:6px 11px 14px"><h1 class="t" style="margin:0;font-size:28px;line-height:1.3;font-weight:500;color:#e8c27a">${title}</h1>${sub ? `<p class="s" style="margin:8px auto 0;max-width:480px;font-size:16px;line-height:1.55;color:#d9c9b4">${sub}</p>` : ''}</div>`;
const label = s => `<div style="font-size:14px;line-height:1.5;color:#9a8a75;padding:0 0 4px">${s}</div>`;
// Spalten nebeneinander, wenn Platz ist. Die Outlook-Zeilen sind nur für Outlook am PC.
const cols = (list, ar) => { const w = Math.floor(714 / list.length), side = ar ? 'right' : 'left'; return `<!--[if mso]><table role="presentation" width="714"><tr><![endif]--><div style="font-size:0;text-align:${side}">${list.map(x => `<!--[if mso]><td width="${w}" valign="top"><![endif]--><div class="c" style="display:inline-block;width:100%;max-width:${w}px;vertical-align:top"><div dir="${ar ? 'rtl' : 'ltr'}" style="padding:8px 11px;font-size:16px;text-align:${side}">${x}</div></div><!--[if mso]></td><![endif]-->`).join('')}</div><!--[if mso]></tr></table><![endif]-->`; };
const button = (href, text, ghost) => `<a href="${esc(href)}" style="display:block;margin:0 0 10px;background:${ghost ? '#0b0a09' : '#e8c27a'};color:${ghost ? '#e8c27a' : '#1a1204'};border:1px solid ${ghost ? '#5a4a2a' : '#e8c27a'};text-decoration:none;text-align:center;${FONT}font-weight:600;font-size:17px;line-height:1.3;padding:14px 12px;border-radius:14px">${esc(text)}</a>`;
const img = (n, w, alt, style = '') => `<img src="${SITE}assets/img/${n}" width="${w}" alt="${esc(alt)}" style="display:block;width:100%;max-width:${w}px;height:auto;border:0;margin:0 auto;color:#e8c27a;font-size:14px;${style}">`;
const payLogos = n => img('mail-zahlen.png', 340, n.ways, 'padding:4px 0 6px'); // Visa, Mastercard, Google Pay, PayPal, Revolut
const waLogo = (href, text) => `<a href="${esc(href)}" style="display:block;background:#0f1f15;color:#fff4e6;border:1px solid #25D366;text-decoration:none;text-align:center;${FONT}font-weight:600;font-size:16px;line-height:24px;padding:12px;border-radius:14px"><img src="${SITE}assets/img/mail-whatsapp.png" width="24" height="24" alt="" style="vertical-align:middle;border:0"><span style="vertical-align:middle">&nbsp;&nbsp;${esc(text)}</span></a>`;
const note = s => `<div style="text-align:center;font-size:14px;line-height:1.5;color:#a8977f;padding:0 0 4px">${s}</div>`;
const panel = (s, cls = '') => `<table${cls ? ` class="${cls}"` : ''} role="presentation" width="100%" cellpadding="0" cellspacing="0" bgcolor="#15110b" style="background:#15110b;border-radius:16px;margin:0 0 14px"><tr><td style="padding:14px 16px">${s}</td></tr></table>`;
const bdi = v => esc(v).replace(/^.+$/gm, z => '\u2068' + z + '\u2069');
// Zeilen wie auf einem Kassenzettel: links der Name, am Rand der Wert. Dritter Wert: Summe (groß)
const rows = (list, ar) => `<table role="presentation" width="100%" cellpadding="0" cellspacing="0">${list.map(([k, v, big]) => { const b = big ? 'border-top:1px solid #3a2f1c;padding:10px 0 2px;' : 'padding:5px 0;', z = big ? 'font-size:19px;font-weight:600;color:#e8c27a;' : 'font-size:16px;'; return `<tr><td valign="top" align="${ar ? 'right' : 'left'}" style="${b}${FONT}${z}line-height:1.45;${big ? '' : 'color:#c9b8a3;'}">${esc(k)}</td><td valign="top" align="${ar ? 'left' : 'right'}" style="${b}${FONT}${z}line-height:1.45;${big ? '' : 'color:#fff4e6;'}word-break:break-word;padding-${ar ? 'right' : 'left'}:14px">${bdi(v)}</td></tr>`; }).join('')}</table>`;

export function thanksMail(lang, name) {
  const t = T[lang], m = t.ok;
  return { subject: m.subject,
    html: shell(lang, m.body, head(m.title, (name ? esc(t.hi(name)) + ' ' : '') + m.body[0].toLowerCase().replace(/^d(?=eine)/, name ? 'd' : 'D').replace(/^y(?=our)/, name ? 'y' : 'Y') + m.body.slice(1)) + `<div style="max-width:340px;margin:0 auto;padding:0 11px">${button(wa(m.msg), m.btn)}${note(m.wa)}</div>`),
    text: [t.hi(name), m.title, m.body, m.wa, wa(m.msg), t.sign + '\n' + t.name].join('\n\n') };
}

// „50 €“ → 50. Nur ein eindeutiger Betrag zählt, sonst null und es wird nichts zusammengerechnet.
const amount = s => { const m = String(s || '').trim().match(/^(?:€\s*)?(\d{1,5})(?:[.,](\d{1,2}))?\s*(?:€|EUR|Euro)?$/i); return m ? Number(m[1] + '.' + (m[2] || '0')) : null; };
export const euro = (n, lang) => (Number.isInteger(n) ? String(n) : n.toFixed(2).replace('.', lang === 'en' ? '.' : ',')) + ' €';
// Betrag, den der Kunde überweist, oder null, wenn er nicht sicher feststeht
export function total(o) {
  const a = amount(o.price), c = amount(o.shipcost);
  if (a === null) return null;
  return o.ship === 'extra' ? (c === null ? null : a + c) : a;
}
const ibanFmt = v => String(v || '').replace(/(.{4})(?=.)/g, '$1 ');
// Zweck der Überweisung: Farbe und voller Name. Banken nehmen nur lateinische Buchstaben, deshalb ä → ae, ß → ss
const latin = v => String(v || '').replace(/ß/g, 'ss').replace(/[äÄöÖüÜ]/g, c => ({ ä: 'ae', Ä: 'Ae', ö: 'oe', Ö: 'Oe', ü: 'ue', Ü: 'Ue' }[c])).normalize('NFKD').replace(/[\u0300-\u036f]/g, '').replace(/[^A-Za-z0-9 .'-]/g, ' ').replace(/\s+/g, ' ').trim();
export const payRef = a => ['Bilal ' + (a.color === 'weiss' ? 'Weiss' : 'Schwarz'), /\p{Script=Latin}/u.test(a.name || '') ? latin(a.name) : ''].filter(Boolean).join(', ').slice(0, 120);
const payText = (lang, pay) => { const m = T[lang].of, r = [pay.revolut && `${m.card}\n${pay.revolut}`, pay.paypal && `${m.pp}\n${pay.paypal}`, pay.iban && `${m.bank}\n${pay.holder}\nIBAN ${ibanFmt(pay.iban)}${pay.bic ? '\nBIC ' + pay.bic : ''}`].filter(Boolean); return r.length ? m.pay + ':\n' + r.join('\n\n') : ''; };
const shipText = (m, o) => (m.ship[o.ship] || m.ship.extra)(o.shipcost);

// o: { name, price, ship: extra|incl|none, shipcost, note, link (Bestellseite), pay }
// Die Bezahl-Daten kommen erst mit der Bestellung, so bleibt das Angebot kurz und niemand bezahlt ohne Adresse.
export function offerMail(lang, o) {
  const t = T[lang], m = t.of, ar = lang === 'ar', ship = shipText(m, o), n = N[lang];
  const inner = head(m.title, (o.name ? esc(t.hi(o.name)) + '<br>' : '') + m.body)
    + (o.note ? `<div style="padding:0 11px">${panel(`<div style="font-size:16px;line-height:1.6;color:#fff4e6">${esc(o.note).replace(/\n/g, '<br>')}</div>`)}</div>` : '')
    + `<div style="max-width:380px;margin:0 auto;padding:0 11px"><div style="text-align:center;padding:0 0 14px"><div dir="ltr" style="font-size:46px;line-height:1.15;font-weight:500;color:#fff4e6">${esc(o.price)}</div>${ship ? `<div style="font-size:15px;line-height:1.5;color:#a8977f">${esc(ship)}</div>` : ''}</div>${button(o.link, m.order)}${payLogos(n)}</div>`
    + `<div style="padding:22px 11px 0;text-align:center"><div style="font-size:19px;line-height:1.5;font-weight:500;color:#e8c27a;padding:0 0 10px">${m.get}</div>${img(`mail-umfang-${lang}.jpg`, 640, m.items.join(', '))}<div style="font-size:15px;line-height:1.6;color:#d9c9b4;padding:12px 0 0">${esc(m.items[0])}<br>${esc(m.items[2])}</div></div>`
    + `<div style="max-width:380px;margin:0 auto;padding:22px 11px 4px">${note(n.next)}<div style="height:10px"></div>${waLogo(wa(m.msg), m.btn)}</div>`;
  return { subject: m.subject, html: shell(lang, `${m.price}: ${o.price}${ship ? ' · ' + ship : ''}`, inner),
    text: [t.hi(o.name), m.title, m.body, o.note, `${m.price}: ${o.price}${ship ? ' (' + ship + ')' : ''}`, m.get + ':\n' + m.items.map(i => '- ' + i).join('\n'), n.next, m.order + ': ' + o.link, m.or + '\n' + wa(m.msg),
      m.reply, t.sign + '\n' + t.name].filter(Boolean).join('\n\n') };
}
// Kurzfassung desselben Angebots für WhatsApp
export function offerChat(lang, o) {
  const t = T[lang], m = t.of, ship = shipText(m, o);
  return [t.hi(o.name), o.note || m.title, `${m.price}: *${o.price}*${ship ? ' (' + ship + ')' : ''}`, m.order + ':\n' + o.link, t.sign + '\n' + t.name].filter(Boolean).join('\n\n');
}
const address = a => [a.name, a.street, [a.zip, a.city].filter(Boolean).join(' '), a.country].filter(Boolean).join('\n');
const orderRows = (d, a) => [[d.color, d.colors[a.color]], [d.ded, a.ded ? [a.ded.head, a.ded.text, a.ded.sign].filter(Boolean).join('\n') : d.no], [d.to, a.pickup ? a.name + '\n' + d.pick : address(a)]];
// Zusammenfassung: Kassenzettel, Widmung und Adresse. Für den Kunden und für dich gleich
function summary(lang, a, of, link) {
  const d = T[lang].od, n = N[lang], ar = lang === 'ar', x = noShip({ ...of, order: a }), sum = of.price ? total(x) : null, home = /^(deutschland|germany|ألمانيا|المانيا)$/i.test(a.country || '');
  const list = [['Bilal ' + d.colors[a.color], of.price || ''], ...(of.price && x.ship === 'extra' ? [[n.ship, of.shipcost || '+']] : []), ...(sum === null ? [] : [[n.total, euro(sum, lang), 1]])];
  const to = a.pickup ? [a.name, d.pick] : [a.name, [a.street, [a.zip, a.city].filter(Boolean).join(' ')].filter(Boolean).join(', '), home ? '' : a.country], g = a.ded;
  return panel(rows(list, ar))
    + (g ? panel(`<div dir="auto" style="text-align:center">${label(link ? n.ded : d.ded)}${g.head ? `<div style="font-size:16px;line-height:1.5;font-weight:600;color:#e8c27a">${esc(g.head)}</div>` : ''}<div style="font-size:16px;line-height:1.55;color:#fff4e6">${esc(g.text).replace(/\s*\n\s*/g, ' ')}</div>${g.sign ? `<div style="font-size:15px;line-height:1.6;color:#e8a04e">${esc(g.sign)}</div>` : ''}</div>`) : '')
    + panel(label(n.to) + `<div style="font-size:16px;line-height:1.5;color:#fff4e6">${to.filter(Boolean).map(bdi).join('<br>')}</div>` + (link ? `<div style="padding-top:4px"><a href="${esc(link)}" style="font-size:14px;color:#e8c27a;text-decoration:underline">${n.change}</a></div>` : ''));
}
// Bestätigung der Bestellung. o: { name, order, price…, link, pay, qr (PNG als Base64) }
export const noShip = o => o.order.pickup ? { ...o, ship: 'none' } : o; // persönliche Übergabe: kein Versand
export function orderMail(lang, o) {
  const t = T[lang], d = t.od, m = t.of, n = N[lang], ar = lang === 'ar', a = o.order, x = noShip(o), pay = o.pay || {}, sum = o.price ? total(x) : null, ref = payRef(a), can = pay.revolut || pay.paypal || pay.iban;
  const first = a.first || String(a.name || o.name || '').split(' ')[0];
  // Ein Knopf öffnet die Bezahlseite (Karte, PayPal, Überweisung zum Kopieren). Der QR-Code steht nur am PC daneben: Am Handy kann man den eigenen Bildschirm nicht scannen.
  const code = pay.iban && o.qr ? panel(`<div style="text-align:center"><img src="cid:giro" width="168" height="168" alt="QR" style="display:inline-block;width:168px;height:168px;border:0;border-radius:12px;background:#ffffff"><div style="padding:8px 0 6px;font-size:14px;line-height:1.5;color:#a8977f">${n.scan}</div><div dir="ltr" style="font-size:14px;line-height:1.65;color:#fff4e6">${esc(pay.holder)}<br>${ibanFmt(pay.iban)}${sum === null ? '' : '<br>' + euro(sum, lang)}<br>${esc(ref)}</div></div>`, 'p') : '';
  const right = can ? button(o.link + '#bezahlen', n.payNow) + payLogos(n) + (code ? `<div class="p" style="height:12px"></div>` + code : '') : '';
  const s = summary(lang, a, o, o.link);
  return { subject: d.subject, ...(code ? { image: { cid: 'giro', name: 'bilal-qr.png', data: o.qr } } : {}),
    html: shell(lang, n.oBody, head(first ? n.thanks[0].replace('{n}', () => esc(first)) : n.thanks[1], n.oBody) + (right ? cols([s, right], ar) : `<div style="max-width:440px;margin:0 auto;padding:0 11px">${s}</div>`), { image: a.color }),
    text: [first ? n.thanks[0].replace('{n}', () => first) : n.thanks[1], n.oBody, o.price ? `${m.price}: ${o.price} ${shipText(m, x)}`.trim() + (sum === null ? '' : `\n${n.total}: ${euro(sum, lang)}`) : '', orderRows(d, a).map(r => r.join(': ')).join('\n'), n.change + ': ' + o.link, payText(lang, pay), pay.iban ? n.ref + ': ' + ref : '', t.sign + '\n' + t.name].filter(Boolean).join('\n\n') };
}
const ownerShell = (preview, title, left, right) => shell('de', preview, head(esc(title)) + cols([left, right]), { image: '', foot: false });
const waButton = phone => { const n = String(phone || '').replace(/\D/g, ''); return n.length > 6 ? button('https://wa.me/' + n, 'WhatsApp öffnen', true) : ''; };
export function ownerOrderMail(r, a, adminUrl, again, of = {}) {
  const who = a.name || r.name || r.email, x = noShip({ ...of, order: a }), sum = of.price ? total(x) : null;
  const contact = [...(r.email ? [['E-Mail', r.email]] : []), ['Telefon', a.phone || r.phone || 'nicht angegeben'], ['Zweck', payRef(a)], ...(a.note ? [['Nachricht', a.note]] : [])];
  const title = (again ? 'Bestellung geändert: ' : 'Neue Bestellung von ') + who;
  return { subject: 'Bilal: ' + title, html: ownerShell(`${T.de.od.colors[a.color]}${sum === null ? '' : ', ' + euro(sum, 'de')}`, title, summary('de', a, of), panel(rows(contact)) + button(adminUrl, 'In der Zentrale öffnen') + waButton(a.phone || r.phone)),
    text: title + '\n\n' + [...orderRows(T.de.od, a), ['Preis', sum === null ? of.price || 'noch keiner' : euro(sum, 'de')], ...contact].map(x => x.join(': ')).join('\n') + '\n\n' + adminUrl };
}

// Benachrichtigung an dich: alle Angaben und zwei Knöpfe
// auto: true = der Kunde hat Preis und Bestell-Link schon automatisch bekommen
export function ownerMail(r, adminUrl, auto = false) {
  const digits = r.phone.replace(/\D/g, ''), LN = { ar: 'Arabisch', de: 'Deutsch', en: 'Englisch' };
  const list = [['Name', r.name || 'nicht angegeben'], ['E-Mail', r.email], ['Telefon', r.phone || 'nicht angegeben'], ['Sprache', LN[r.lang] || r.lang], ...(r.message ? [['Nachricht', r.message]] : [])];
  return { subject: 'Bilal: neue Anfrage' + (r.name ? ' von ' + r.name : ''), html: ownerShell(`${r.name || r.email} interessiert sich für Bilal`, 'Neue Anfrage' + (r.name ? ' von ' + r.name : ''), panel(rows(list)),
    (auto ? note('Preis und Bestell-Link sind schon automatisch beim Kunden. Du musst nichts tun.') + '<div style="height:12px"></div>' : '') + button(adminUrl, auto ? 'In der Zentrale ansehen' : 'Antwort mit Preis senden') + waButton(r.phone)),
    text: list.map(x => x.join(': ')).join('\n') + (auto ? '\n\nPreis und Bestell-Link sind schon automatisch beim Kunden. Du musst nichts tun.\nZentrale: ' : '\n\nAntwort mit Preis: ') + adminUrl + (digits.length > 6 ? '\nWhatsApp: https://wa.me/' + digits : '') };
}

// ---------- Versand
const b64 = s => { const u = new TextEncoder().encode(s); let r = ''; for (let i = 0; i < u.length; i += 8190) r += btoa(String.fromCharCode(...u.subarray(i, i + 8190))); return r; };
const lines = s => s.replace(/.{76}/g, '$&\r\n');
const oneLine = s => String(s).replace(/[\r\n]+/g, ' ');
// Betreff mit Umlauten und Arabisch: in Stücke teilen, ohne ein Zeichen zu zerschneiden
function headerWord(s) {
  const out = []; let cur = '';
  for (const c of oneLine(s)) { if (new TextEncoder().encode(cur + c).length > 42) { out.push(cur); cur = ''; } cur += c; }
  out.push(cur);
  return out.map(x => `=?UTF-8?B?${b64(x)}?=`).join('\r\n ');
}
async function gmail(env, m) {
  const host = env.SMTP_HOST || 'smtp.gmail.com', port = Number(env.SMTP_PORT || 465), test = host === '127.0.0.1';
  const sock = connect({ hostname: host, port }, { secureTransport: test ? 'off' : 'on', allowHalfOpen: false });
  const rd = sock.readable.getReader(), wr = sock.writable.getWriter(), dec = new TextDecoder(), enc = new TextEncoder();
  let buf = '', timer;
  const talk = async (cmd, want) => {
    if (cmd !== null) await wr.write(enc.encode(cmd + '\r\n'));
    for (;;) { // Antwort ist vollständig, wenn eine Zeile „250 …“ (ohne Bindestrich) da ist
      const e = buf.match(/^(\d{3}) .*\r\n/m);
      if (e) { const all = buf; buf = ''; if (e[1] !== want) throw new Error('SMTP ' + all.slice(0, 160).trim()); return; }
      const { value, done } = await rd.read();
      if (done) throw new Error('SMTP Verbindung beendet');
      buf += dec.decode(value, { stream: true });
    }
  };
  const run = async () => {
    const cut = 'b' + crypto.randomUUID().replace(/-/g, ''), user = env.GMAIL_USER.trim();
    const part = (type, body) => `--${cut}\r\nContent-Type: ${type}; charset=utf-8\r\nContent-Transfer-Encoding: base64\r\n\r\n${lines(b64(body))}\r\n`;
    // Mit Bild: HTML und Bild gehören zusammen (multipart/related), das Bild steckt in der E-Mail und muss nicht geladen werden
    const rel = cut + 'r', html = !m.image ? part('text/html', m.html) : `--${cut}\r\nContent-Type: multipart/related; boundary="${rel}"\r\n\r\n` + part('text/html', m.html).replace('--' + cut, '--' + rel)
      + `--${rel}\r\nContent-Type: image/png; name="${m.image.name}"\r\nContent-Transfer-Encoding: base64\r\nContent-ID: <${m.image.cid}>\r\nContent-Disposition: inline; filename="${m.image.name}"\r\n\r\n${lines(m.image.data)}\r\n--${rel}--\r\n`;
    await talk(null, '220');
    await talk('EHLO bilal', '250');
    await talk('AUTH PLAIN ' + b64(`\0${user}\0${env.GMAIL_APP_PASSWORD.replace(/\s/g, '')}`), '235');
    await talk(`MAIL FROM:<${user}>`, '250');
    await talk(`RCPT TO:<${m.to}>`, '250');
    await talk('DATA', '354');
    await talk([`From: Bilal <${user}>`, `To: <${m.to}>`, ...(m.replyTo ? [`Reply-To: <${oneLine(m.replyTo)}>`] : []), `Subject: ${headerWord(m.subject)}`, `Date: ${new Date().toUTCString().replace('GMT', '+0000')}`,
      `Message-ID: <${crypto.randomUUID()}@${user.split('@')[1]}>`, 'MIME-Version: 1.0', `Content-Type: multipart/alternative; boundary="${cut}"`, '', part('text/plain', m.text) + html + `--${cut}--`, '.'].join('\r\n'), '250');
    await wr.write(enc.encode('QUIT\r\n')).catch(() => {});
  };
  try { await Promise.race([run(), new Promise((_, no) => { timer = setTimeout(() => no(new Error('SMTP Zeit abgelaufen')), 20000); })]); }
  finally { clearTimeout(timer); sock.close().catch(() => {}); }
}
async function resend(env, from, m) {
  const r = await fetch('https://api.resend.com/emails', { method: 'POST', headers: { authorization: 'Bearer ' + env.RESEND_API_KEY, 'content-type': 'application/json' },
    body: JSON.stringify({ from, to: [m.to], subject: oneLine(m.subject), html: m.html, text: m.text, reply_to: m.replyTo || undefined,
      attachments: m.image ? [{ filename: m.image.name, content: m.image.data, content_id: m.image.cid }] : undefined }) });
  if (!r.ok) throw new Error('Resend ' + r.status + ' ' + (await r.text()).slice(0, 160));
}
export const canMailCustomers = env => !!((env.GMAIL_USER && env.GMAIL_APP_PASSWORD) || (env.MAIL_FROM && env.RESEND_API_KEY));
// Liefert '' bei Erfolg, sonst eine kurze Fehlermeldung. Wirft nie, damit eine Anfrage nie an der E-Mail scheitert.
export async function deliver(env, m) {
  try {
    if (!/^[^\s@<>]+@[^\s@<>]+\.[^\s@<>]{2,}$/.test(m.to || '')) return 'Adresse ungültig';
    const own = m.to === env.OWNER_EMAIL;
    if (own && env.RESEND_API_KEY) { // an dich
      try { await resend(env, env.MAIL_FROM || 'Bilal <onboarding@resend.dev>', m); return ''; } catch (e) { if (!canMailCustomers(env)) throw e; }
    }
    if (env.GMAIL_USER && env.GMAIL_APP_PASSWORD) { await gmail(env, m); return ''; }
    if (env.MAIL_FROM && env.RESEND_API_KEY) { await resend(env, env.MAIL_FROM, m); return ''; }
    return 'Kein Absender eingerichtet';
  } catch (e) { const s = String(e && e.message || e); console.log('E-Mail Fehler', s); return s.slice(0, 200); }
}
