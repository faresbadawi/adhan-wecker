// QR-Code für Überweisungen (GiroCode/EPC) als kleines PNG. Banking-Apps lesen daraus Empfänger, IBAN und Betrag.
import qrcode from './vendor/qrcode.js';

const crc = u => { let c = ~0; for (const b of u) { c ^= b; for (let k = 0; k < 8; k++) c = c & 1 ? (c >>> 1) ^ 0xedb88320 : c >>> 1; } return ~c >>> 0; };
const be = n => [n >>> 24, (n >>> 16) & 255, (n >>> 8) & 255, n & 255];
const chunk = (type, data) => { const u = new Uint8Array([...new TextEncoder().encode(type), ...data]); return [...be(data.length), ...u, ...be(crc(u))]; };
async function png(size, dark) {
  const row = Math.ceil(size / 8) + 1, raw = new Uint8Array(row * size);
  for (let y = 0; y < size; y++) for (let x = 0; x < size; x++) if (!dark(x, y)) raw[y * row + 1 + (x >> 3)] |= 128 >> (x & 7);
  const z = new Uint8Array(await new Response(new Blob([raw]).stream().pipeThrough(new CompressionStream('deflate'))).arrayBuffer());
  return new Uint8Array([137, 80, 78, 71, 13, 10, 26, 10, ...chunk('IHDR', [...be(size), ...be(size), 1, 0, 0, 0, 0]), ...chunk('IDAT', z), ...chunk('IEND', [])]);
}
// Liefert das PNG als Base64 oder '' (ein Fehler hier darf nie eine E-Mail aufhalten)
export async function giro(pay, amount, ref) {
  try {
    if (!pay.iban || !pay.holder) return '';
    const text = ['BCD', '002', '1', 'SCT', pay.bic || '', pay.holder.slice(0, 70), pay.iban, amount ? 'EUR' + amount.toFixed(2) : '', '', '', ref || 'Bilal'].join('\n');
    const q = qrcode(0, 'M'); q.addData(String.fromCharCode(...new TextEncoder().encode(text)), 'Byte'); q.make();
    const n = q.getModuleCount(), s = 7, m = 4;
    const u = await png((n + 2 * m) * s, (x, y) => { const a = Math.floor(x / s) - m, b = Math.floor(y / s) - m; return a >= 0 && b >= 0 && a < n && b < n && q.isDark(b, a); });
    return btoa(String.fromCharCode(...u));
  } catch (e) { console.log('QR Fehler', String(e && e.message || e)); return ''; }
}
