// Anfragen, Angebote und Bestellungen
import { byZip, elsewhere } from './address.js';
import { giro } from './qr.js';
import { json, now, clip, sha256 } from './index.js';
import { offerMail, offerChat, orderMail, ownerOrderMail, deliver, mailLang, canMailCustomers, total, noShip, payRef, euro as money, thanksMail } from './mail.js';

export const STATUS = ['neu', 'angebot', 'bestellt', 'bezahlt', 'verschickt', 'erledigt', 'abgesagt'];
// Tabelle der Anfragen; neue Spalten kommen bei einer älteren Datenbank dazu
const COLS = { mail: "TEXT NOT NULL DEFAULT ''", offer_at: 'INTEGER', offer_price: "TEXT NOT NULL DEFAULT ''", offer: "TEXT NOT NULL DEFAULT ''",
  status: "TEXT NOT NULL DEFAULT 'neu'", token: "TEXT NOT NULL DEFAULT ''", ord: "TEXT NOT NULL DEFAULT ''", ord_at: 'INTEGER', ord_n: 'INTEGER NOT NULL DEFAULT 0', note: "TEXT NOT NULL DEFAULT ''" };
export async function contactTable(env) {
  await env.DB.prepare('CREATE TABLE IF NOT EXISTS contact (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT, email TEXT, phone TEXT, message TEXT, lang TEXT, created INTEGER, ip_hash TEXT)').run();
  const have = new Set((await env.DB.prepare('PRAGMA table_info(contact)').all()).results.map(c => c.name));
  for (const [c, type] of Object.entries(COLS)) if (!have.has(c)) await env.DB.prepare(`ALTER TABLE contact ADD COLUMN ${c} ${type}`).run();
}
const parse = s => { try { return JSON.parse(s) || null; } catch { return null; } };

// Preis, Versand und Bezahl-Daten merkt sich die Zentrale nur in der Datenbank. Sie gehören nicht in den Code, das Repository ist öffentlich.
const KEYS = ['price', 'ship', 'shipcost', 'paypal', 'revolut', 'iban', 'bic', 'holder'];
async function defaults(env) {
  await env.DB.prepare('CREATE TABLE IF NOT EXISTS settings (key TEXT PRIMARY KEY, value TEXT NOT NULL)').run();
  const { results } = await env.DB.prepare("SELECT key, value FROM settings WHERE key LIKE 'offer.%'").all();
  return Object.fromEntries(results.map(r => [r.key.slice(6), r.value]));
}
const payOf = o => ({ paypal: o.paypal || '', revolut: o.revolut || '', iban: o.iban || '', bic: o.bic || '', holder: o.holder || '' });
const LINK = { paypal: /^https:\/\/(www\.)?(paypal\.me|paypal\.com)\/\S+$/i, revolut: /^https:\/\/(www\.)?revolut\.(me|com)\/\S+$/i };
const ibanOk = v => /^[A-Z]{2}\d{2}[A-Z0-9]{11,30}$/.test(v) && [...(v.slice(4) + v.slice(0, 4))].reduce((r, c) => Number(String(r) + parseInt(c, 36)) % 97, 0) === 1;
const euro = v => (/^[\d.,\s]+$/.test(v) ? v.trim() + ' €' : v);

async function token(env, r) {
  if (r.token) return r.token;
  const t = crypto.randomUUID().replace(/-/g, '');
  await env.DB.prepare("UPDATE contact SET token = ? WHERE id = ? AND token = ''").bind(t, r.id).run();
  return (await env.DB.prepare('SELECT token FROM contact WHERE id = ?').bind(r.id).first()).token;
}

// how: preview (nur ansehen), send (E-Mail), wa (Text für WhatsApp)
async function offer(env, b, how, origin) {
  const r = await env.DB.prepare('SELECT * FROM contact WHERE id = ?').bind(b.id | 0).first();
  if (!r) return json({ error: 'Anfrage nicht gefunden' }, 404);
  const o = { price: euro(clip(b.price, 30).trim()), ship: ['extra', 'incl', 'none'].includes(b.ship) ? b.ship : 'extra', shipcost: euro(clip(b.shipcost, 20).trim()),
    paypal: clip(b.paypal, 200).trim(), revolut: clip(b.revolut, 200).trim(), iban: clip(b.iban, 50).replace(/\s/g, '').toUpperCase(), bic: clip(b.bic, 14).replace(/\s/g, '').toUpperCase(), holder: clip(b.holder, 80).trim() };
  if (!/\d/.test(o.price)) return json({ error: 'Bitte einen Preis eintragen' }, 400);
  for (const k of ['paypal', 'revolut']) if (o[k] && !LINK[k].test(o[k])) return json({ error: `Der ${k === 'paypal' ? 'PayPal' : 'Revolut'}-Link sieht nicht richtig aus` }, 400);
  if (o.iban && !ibanOk(o.iban)) return json({ error: 'Die IBAN stimmt nicht, bitte prüfen' }, 400);
  if (o.iban && !o.holder) return json({ error: 'Bitte den Kontoinhaber eintragen' }, 400);
  const lang = mailLang(b.lang || r.lang);
  const full = { ...o, name: clip(b.name ?? r.name, 80).trim(), note: clip(b.note, 1500).trim(), link: `${origin}/bestellung/${await token(env, r)}`, pay: payOf(o) };
  if (how === 'preview') { const m = offerMail(lang, full); return json({ subject: m.subject, html: m.html }); }
  if (how === 'send') {
    if (!r.email) return json({ error: 'Keine E-Mail-Adresse hinterlegt' }, 400);
    const err = await deliver(env, { to: r.email, replyTo: env.OWNER_EMAIL, ...offerMail(lang, full) });
    if (err) return json({ error: 'Nicht gesendet: ' + err }, 502);
  }
  await defaults(env);
  await env.DB.batch([
    env.DB.prepare("UPDATE contact SET offer_at = ?, offer_price = ?, offer = ?, lang = ?, status = CASE WHEN status = 'neu' THEN 'angebot' ELSE status END WHERE id = ?")
      .bind(now(), o.price, JSON.stringify({ price: o.price, ship: o.ship, shipcost: o.shipcost }), lang, r.id),
    ...KEYS.map(k => env.DB.prepare('INSERT INTO settings (key, value) VALUES (?, ?) ON CONFLICT(key) DO UPDATE SET value = excluded.value').bind('offer.' + k, o[k])),
  ]);
  return json({ ok: true, ...(how === 'wa' ? { text: offerChat(lang, full) } : {}) });
}

// Automatische Antwort auf eine Anfrage: Dank, Preis und der eigene Bestell-Link. Ohne gespeicherten Preis nur der Dank.
// Hat jemand etwas dazugeschrieben, bleibt die Anfrage „neu“, damit du persönlich antwortest.
export async function autoOffer(env, r, origin) {
  const d = await defaults(env);
  if (!/\d/.test(d.price || '')) return thanksMail(r.lang, r.name);
  const o = { price: d.price, ship: d.ship || 'extra', shipcost: d.shipcost || '' }, link = `${origin}/bestellung/${await token(env, r)}`;
  return { ...offerMail(r.lang, { ...o, name: r.name, link }), sent: () => env.DB.prepare("UPDATE contact SET offer_at = ?, offer_price = ?, offer = ?, status = CASE WHEN status = 'neu' AND message = '' THEN 'angebot' ELSE status END WHERE id = ?")
    .bind(now(), o.price, JSON.stringify(o), r.id).run() };
}

// Verwaltung (Passwort ist schon geprüft)
export async function requests(req, env, path) {
  await contactTable(env);
  const origin = new URL(req.url).origin;
  if (path === '/admin/api/requests' && req.method === 'GET') {
    const { results } = await env.DB.prepare('SELECT id, name, email, phone, message, lang, created, mail, offer_at, offer_price, status, ord, ord_at, note FROM contact ORDER BY created DESC LIMIT 1000').all();
    return json({ now: now(), requests: results.map(r => ({ ...r, ord: parse(r.ord) })), offer: await defaults(env), sender: canMailCustomers(env) });
  }
  if (req.method !== 'POST') return json({ error: 'method' }, 405);
  const b = await req.json().catch(() => ({})), id = b.id | 0;
  if (path === '/admin/api/requests/delete') { await env.DB.prepare('DELETE FROM contact WHERE id = ?').bind(id).run(); return json({ ok: true }); }
  if (path === '/admin/api/requests/save') {
    if (!STATUS.includes(b.status)) return json({ error: 'status' }, 400);
    await env.DB.prepare('UPDATE contact SET status = ?, note = ? WHERE id = ?').bind(b.status, clip(b.note, 1000).trim(), id).run();
    return json({ ok: true });
  }
  if (path === '/admin/api/requests/add') { // jemand hat sich auf WhatsApp oder persönlich gemeldet
    const name = clip(b.name, 80).trim(), email = clip(b.email, 120).trim().toLowerCase(), phone = clip(b.phone, 40).trim();
    if (!name && !email && !phone) return json({ error: 'Bitte einen Namen eintragen' }, 400);
    if (email && !/^[^\s@<>]+@[^\s@<>]+\.[^\s@<>]{2,}$/.test(email)) return json({ error: 'Die E-Mail-Adresse stimmt nicht' }, 400);
    const r = await env.DB.prepare("INSERT INTO contact (name, email, phone, message, lang, created, ip_hash, mail) VALUES (?, ?, ?, '', ?, ?, '', 'selbst')").bind(name, email, phone, mailLang(b.lang), now()).run();
    return json({ ok: true, id: r.meta.last_row_id });
  }
  if (path === '/admin/api/requests/link') {
    const r = await env.DB.prepare('SELECT id, token FROM contact WHERE id = ?').bind(id).first();
    return r ? json({ link: `${origin}/bestellung/${await token(env, r)}` }) : json({ error: 'Anfrage nicht gefunden' }, 404);
  }
  const how = path.match(/^\/admin\/api\/offer\/(preview|send|wa)$/);
  return how ? offer(env, b, how[1], origin) : json({ error: 'not found' }, 404);
}

// Vorschläge für die Adresse, nur mit gültigem Bestell-Link
async function addressApi(req) {
  const b = await req.json().catch(() => ({})), zip = clip(b.zip, 5), street = clip(b.street, 80).trim(), city = clip(b.city, 80).trim();
  try {
    if (/^\d{5}$/.test(zip)) return json(await byZip(zip));
    if (street.length > 2 && city.length > 1) return json({ items: await elsewhere(street, city) });
  } catch (e) { return json({ error: 'offline' }, 503); }
  return json({ error: 'missing' }, 400);
}

async function blank(env) {
  const d = await defaults(env), offer = /\d/.test(d.price || '') ? { price: d.price, ship: d.ship || 'extra', shipcost: d.shipcost || '' } : {};
  return { id: 0, name: '', email: '', phone: '', lang: '', status: 'neu', ord: '', ord_n: 0, offer: JSON.stringify(offer) };
}
// Bestellseite des Kunden. Der Schlüssel in der Adresse ist zufällig und steht nur in seinem Angebot.
export async function orderApi(req, env, ctx, path) {
  const [key, sub] = path.split('/');
  const neu = key === 'neu'; // Knopf auf der Webseite: Der Kunde bestellt direkt, die Anfrage entsteht erst beim Absenden
  if (!neu && !/^[0-9a-f]{32}$/.test(key)) return json({ error: 'not found' }, 404);
  await contactTable(env);
  const r = neu ? await blank(env) : await env.DB.prepare('SELECT * FROM contact WHERE token = ?').bind(key).first();
  if (!r) return json({ error: 'not found' }, 404);
  const open = ['neu', 'angebot', 'bestellt'].includes(r.status), of = parse(r.offer) || {}, pay = payOf(await defaults(env));
  // QR-Code für die Überweisung, mit dem Betrag dieser Bestellung
  const info = async order => { const sum = of.price ? total(noShip({ ...of, order })) : null; return { qr: await giro(pay, sum, payRef(order)), ref: payRef(order), sum: sum === null ? '' : money(sum, 'de') }; };
  if (req.method === 'GET') return json({ neu, ...(r.ord && open ? await info(parse(r.ord) || {}) : {}), name: r.name, phone: r.phone, lang: mailLang(r.lang), offer: of, order: parse(r.ord), open, pay: r.ord && open ? pay : null });
  if (req.method !== 'POST') return json({ error: 'method' }, 405);
  if (!open) return json({ error: 'closed' }, 409);
  if (sub) return sub === 'address' ? addressApi(req) : json({ error: 'not found' }, 404);
  if (r.ord_n >= 10) return json({ error: 'later' }, 429);
  const b = await req.json().catch(() => ({})), s = (v, n) => clip(v, n).trim();
  const a = { color: b.color === 'weiss' ? 'weiss' : 'schwarz', pickup: !!b.pickup, first: s(b.first, 40), last: s(b.last, 40), name: s([s(b.first, 40), s(b.last, 40)].filter(Boolean).join(' ') || b.name, 81), street: s(b.street, 120), zip: s(b.zip, 12), city: s(b.city, 80), country: s(b.country, 60), phone: s(b.phone, 40), note: s(b.note, 600),
    ded: b.ded ? { lang: mailLang(b.ded.lang), who: s(b.ded.who, 20), head: s(b.ded.head, 60), text: s(b.ded.text, 180), sign: s(b.ded.sign, 60) } : null };
  if (!['schwarz', 'weiss'].includes(b.color) || !/\S\s+\S/.test(a.name) || (!a.pickup && !(a.street && a.zip && a.city && a.country)) || (a.ded && !a.ded.text && !a.ded.head)) return json({ error: 'missing' }, 400);
  if (a.pickup) a.street = a.zip = a.city = a.country = '';
  const lang = mailLang(b.lang || r.lang), url = new URL(req.url).origin;
  if (neu) {
    if (b.website) return json({ error: 'missing' }, 400); // Falle für Bots
    const email = s(b.email, 120).toLowerCase(), hash = (await sha256('bilal:' + (req.headers.get('cf-connecting-ip') || ''))).slice(0, 16);
    if (!/^[^\s@<>]+@[^\s@<>]+\.[^\s@<>]{2,}$/.test(email)) return json({ error: 'email' }, 400);
    const recent = await env.DB.prepare('SELECT COUNT(*) AS n FROM contact WHERE ip_hash = ? AND created > ?').bind(hash, now() - 3600).first();
    if (recent && recent.n >= 5) return json({ error: 'later' }, 429);
    const t = crypto.randomUUID().replace(/-/g, '');
    const ins = await env.DB.prepare("INSERT INTO contact (name, email, phone, message, lang, created, ip_hash, token, offer, offer_price, offer_at) VALUES (?, ?, ?, '', ?, ?, ?, ?, ?, ?, ?)")
      .bind(a.name, email, a.phone, lang, now(), hash, t, r.offer, of.price || '', of.price ? now() : null).run();
    Object.assign(r, { id: ins.meta.last_row_id, name: a.name, email, phone: a.phone, token: t });
  }
  const link = `${url}/bestellung/${neu ? r.token : key}`;
  await env.DB.prepare("UPDATE contact SET ord = ?, ord_at = ?, ord_n = ord_n + 1, lang = ?, status = 'bestellt' WHERE id = ?").bind(JSON.stringify(a), now(), lang, r.id).run();
  const extra = await info(a);
  ctx.waitUntil(Promise.all([
    deliver(env, { to: env.OWNER_EMAIL, replyTo: r.email || undefined, ...ownerOrderMail(r, a, `${url}/#anfrage=${r.id}`, !!r.ord, of) }),
    r.email ? deliver(env, { to: r.email, replyTo: env.OWNER_EMAIL, ...orderMail(lang, { name: r.name || a.name, order: a, ...of, link, pay, qr: extra.qr }) }).then(err => neu ? env.DB.prepare('UPDATE contact SET mail = ? WHERE id = ?').bind(err || 'ok', r.id).run() : null) : null,
  ]));
  return json({ ok: true, pay, ...(neu ? { key: r.token } : {}), ...extra });
}
