// Orte und Straßen für die Bestellseite, damit sie beim Tippen Vorschläge und Korrekturen zeigen kann.
// Quelle: OpenPLZ (openplzapi.org, Daten von OpenStreetMap), kostenlos und ohne Schlüssel. Die Zentrale fragt selbst nach:
// OpenPLZ sieht nur Postleitzahl oder Straße mit Ort, nie Name, Hausnummer oder IP-Adresse des Kunden.
const API = 'https://openplzapi.org/de/';
async function get(path, query) {
  const r = await fetch(API + path + '?' + new URLSearchParams(query), { headers: { accept: 'application/json' }, signal: AbortSignal.timeout(5000), cf: { cacheTtl: 604800, cacheEverything: true } });
  if (!r.ok) throw new Error('openplz ' + r.status);
  return { list: await r.json(), pages: Number(r.headers.get('x-total-pages')) || 1 };
}
const long = s => s.replace(/str\.(?=$|[\s-])/g, 'straße').replace(/Str\.(?=$|[\s-])/g, 'Straße');
const uniq = a => [...new Set(a.filter(Boolean))];

// Postleitzahl → { cities, streets }
export async function byZip(zip) {
  const streets = page => get('Streets', { postalCode: zip, page, pageSize: 50 });
  const [places, first] = await Promise.all([get('Localities', { postalCode: zip }), streets(1)]);
  const rest = await Promise.all(Array.from({ length: Math.min(first.pages, 20) - 1 }, (_, i) => streets(i + 2)));
  return { cities: uniq(places.list.map(p => p.name)), streets: uniq([first, ...rest].flatMap(p => p.list).map(s => long(s.name))) };
}
// Straße gibt es bei dieser Postleitzahl nicht: gibt es sie woanders im selben Ort?
export async function elsewhere(street, city) {
  const start = street.replace(/(str)(aße|asse|\.)?$/i, '$1').replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
  const { list } = await get('Streets', { name: '^' + start, locality: city, page: 1, pageSize: 10 });
  return list.map(s => ({ street: long(s.name), zip: s.postalCode, city: s.locality }));
}
