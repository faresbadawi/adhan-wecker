// Bilal – Produktseite: Sprache, Scroll-Szenen, Muster zeichnen, Simulator bei Bedarf laden.
import { T, LANGS, GUIDE, GUIDE_AR } from './i18n.js?v=202701010000';

const reduce = matchMedia('(prefers-reduced-motion: reduce)').matches;
const $ = s => document.querySelector(s);
const $$ = s => [...document.querySelectorAll(s)];
const clamp = (v, a = 0, b = 1) => Math.min(b, Math.max(a, v));

// ---------- Sprache
// Reihenfolge: Link (?lang=), eigene Wahl von früher, Sprache des Geräts, sonst Englisch
const merke = l => { try { localStorage.setItem('bilal-sprache', l); } catch {} };
const ausLink = new URLSearchParams(location.search).get('lang');
let lang = '';
try { lang = localStorage.getItem('bilal-sprache'); } catch {}
if (LANGS.includes(ausLink)) merke(lang = ausLink);
if (!LANGS.includes(lang)) lang = (navigator.languages || [navigator.language || '']).map(l => l.slice(0, 2).toLowerCase()).find(l => LANGS.includes(l)) || 'en';
const listeners = [];
export const onLang = fn => listeners.push(fn);
export const t = k => (T[k] && T[k][lang]) ?? '';
const html = s => s.replace(/<g>/g, '<span class="gold">').replace(/<\/g>/g, '</span>');

function setLang(l) {
  lang = l;
  document.documentElement.lang = l;
  document.documentElement.dir = l === 'ar' ? 'rtl' : 'ltr';
  document.title = t('title');
  $$('[data-t]').forEach(el => { el.innerHTML = html(t(el.dataset.t)); });
  $$('[data-ph]').forEach(el => { el.placeholder = t(el.dataset.ph); });
  $$('[data-t-aria]').forEach(el => { el.setAttribute('aria-label', t(el.dataset.tAria)); });
  // Produktfotos zeigen die Uhr in derselben Sprache
  $$('[data-img]').forEach(img => { img.src = `assets/img/${img.dataset.img}${l === 'ar' ? '' : '-' + l}.webp?v=202612292000`; });
  $$('.lang button').forEach(b => b.classList.toggle('sel', b.dataset.lang === l));
  movePill();
  $('#guideLink').href = GUIDE[l];
  $('#guideLink2').href = GUIDE_AR;
  $('#guideLink2').style.display = 'none'; // jede Sprache hat jetzt ihre eigene Anleitung
  splitStatement();
  listeners.forEach(fn => fn(l));
  requestAnimationFrame(onScroll);
}
// Sprachknopf: goldene Markierung gleitet zur gewählten Sprache, der Inhalt blendet weich über
const langBox = $('.lang'), pill = document.createElement('span');
pill.className = 'pill';
langBox.prepend(pill);
function movePill() {
  const b = langBox.querySelector('button.sel');
  if (!b) return;
  pill.style.left = b.offsetLeft + 'px';
  pill.style.width = b.offsetWidth + 'px';
}
addEventListener('resize', movePill);
document.fonts && document.fonts.ready.then(movePill);
$$('.lang button').forEach(b => b.onclick = () => {
  merke(b.dataset.lang);
  if (b.dataset.lang === lang) return;
  $$('.lang button').forEach(x => x.classList.toggle('sel', x === b));
  movePill();
  if (reduce) { setLang(b.dataset.lang); return; }
  document.body.classList.add('switching');
  setTimeout(() => { setLang(b.dataset.lang); requestAnimationFrame(() => document.body.classList.remove('switching')); }, 260);
});
window.bilalLang = () => lang;

// ---------- Kopfzeile
const nav = $('#nav');

// Menü ☰ mit allen Abschnitten; schließt bei Auswahl, Klick daneben oder Esc
{
  const btn = $('#menuBtn'), panel = $('#menuPanel');
  const set = open => {
    panel.classList.toggle('open', open);
    btn.classList.toggle('open', open);
    btn.setAttribute('aria-expanded', open);
    panel.setAttribute('aria-hidden', !open);
    if (open) nav.classList.add('solid');
  };
  btn.onclick = e => { e.stopPropagation(); set(!panel.classList.contains('open')); };
  panel.addEventListener('click', e => { if (e.target.closest('a')) set(false); });
  addEventListener('click', e => { if (!e.target.closest('#menuPanel')) set(false); });
  addEventListener('keydown', e => { if (e.key === 'Escape') set(false); });
}

// ---------- Einblenden
const io = new IntersectionObserver(es => es.forEach(e => {
  if (e.isIntersecting) { e.target.classList.add('in'); io.unobserve(e.target); }
}), { threshold: 0.12 });
$$('.rv').forEach(el => io.observe(el));

// ---------- Muster als Linien, die sich zeichnen
const SVGNS = 'http://www.w3.org/2000/svg';
function build(svg, data, opts = {}) {
  const { cx = data.w / 2, cy = data.h / 2 } = opts;
  const g = document.createElementNS(SVGNS, 'g');
  const maxD = Math.hypot(data.w, data.h) / 2;
  const list = data.paths.map(p => {
    const el = document.createElementNS(SVGNS, 'path');
    el.setAttribute('d', p.d);
    g.appendChild(el);
    return { el, k: Math.hypot(p.cx - cx, p.cy - cy) / maxD, len: 1 }; // k: 0 = Mitte, 1 = Rand
  });
  svg.appendChild(g);
  // Echte Pfadlängen (statt pathLength): so zeichnet jeder Browser die Linien bis zum Ende
  list.forEach(q => { q.len = q.el.getTotalLength() || 1; });
  return list;
}
// Linie zu einem Anteil 0..1 zeichnen; bei 1 ganz ohne Strichelung, damit nichts offen bleibt
function setDraw(q, v) {
  if (v >= 1) { q.el.style.strokeDasharray = 'none'; q.el.style.strokeDashoffset = '0'; return; }
  q.el.style.strokeDasharray = q.len;
  q.el.style.strokeDashoffset = q.len * (1 - v);
}
// Linienstärke in Bildschirm-Pixeln unabhängig vom Maßstab der Zeichnung
function fitStroke(svg, px) {
  const r = svg.getBoundingClientRect(), vb = svg.viewBox.baseVal;
  if (!r.width || !vb.width) return;
  const slice = svg.getAttribute('preserveAspectRatio') === 'xMidYMid slice';
  const k = slice ? Math.max(r.width / vb.width, r.height / vb.height) : Math.min(r.width / vb.width, r.height / vb.height);
  svg.style.setProperty('--sw', (px / k).toFixed(3));
}

// Bühne: zeichnet sich von der Mitte nach außen, einmal beim Laden
fetch('assets/muster-buehne.json').then(r => r.json()).then(data => {
  const svg = $('#heroDraw');
  svg.setAttribute('viewBox', `0 0 ${data.w} ${data.h}`);
  const list = build(svg, data);
  const fit = () => fitStroke(svg, 1);
  fit(); addEventListener('resize', fit);
  if (reduce) { list.forEach(p => setDraw(p, 1)); return; }
  list.forEach(p => setDraw(p, 0));
  const t0 = performance.now(), DUR = 4200;
  (function step(now) {
    const k = (now - t0) / DUR;
    list.forEach(p => {
      const local = clamp((k - p.k * 0.55) / 0.45);
      setDraw(p, 1 - Math.pow(1 - local, 3));
    });
    if (k < 1.05) requestAnimationFrame(step);
    else list.forEach(p => setDraw(p, 1));
  })(t0);
});

// Ornament: zeichnet sich von allein (sobald der Abschnitt im Bild ist), im Kreis
let motif = null, motifStart = 0;
const MOTIF_DUR = 7000;
fetch('assets/muster-kreis.json').then(r => r.json()).then(data => {
  const svg = $('#motifDraw');
  const clip = document.createElementNS(SVGNS, 'clipPath');
  clip.id = 'mclip';
  const c = document.createElementNS(SVGNS, 'circle');
  c.setAttribute('cx', 500); c.setAttribute('cy', 500); c.setAttribute('r', 470);
  clip.appendChild(c);
  svg.appendChild(clip);
  const ring = document.createElementNS(SVGNS, 'circle');
  ring.setAttribute('class', 'ring'); ring.setAttribute('cx', 500); ring.setAttribute('cy', 500); ring.setAttribute('r', 488);
  svg.appendChild(ring);
  const ringLen = 2 * Math.PI * 488;
  ring.style.strokeDasharray = ringLen; ring.style.strokeDashoffset = ringLen;
  // Goldverlauf über das ganze Muster
  const defs = document.createElementNS(SVGNS, 'defs');
  defs.innerHTML = '<linearGradient id="mgold" gradientUnits="userSpaceOnUse" x1="0" y1="0" x2="1000" y2="1000">' +
    '<stop offset="0" stop-color="#f6d690"/><stop offset=".35" stop-color="#c9a45c"/><stop offset=".55" stop-color="#fff0c4"/>' +
    '<stop offset=".75" stop-color="#b8893a"/><stop offset="1" stop-color="#e8c27a"/></linearGradient>';
  svg.appendChild(defs);
  const list = build(svg, data, { cx: 500, cy: 500 });
  const lines = svg.lastChild;
  lines.setAttribute('class', 'lines');
  lines.setAttribute('clip-path', 'url(#mclip)');
  // Leuchtender Stiftkopf: ein kurzes, helles Stück, das vorne an jeder Linie mitläuft
  const heads = document.createElementNS(SVGNS, 'g');
  heads.setAttribute('class', 'heads');
  heads.setAttribute('clip-path', 'url(#mclip)');
  list.forEach(q => {
    const h = q.el.cloneNode();
    q.hl = Math.max(q.len * 0.04, 5);
    h.style.strokeDasharray = `${q.hl} ${q.len * 3}`;
    h.style.strokeDashoffset = q.hl;
    h.style.opacity = 0;
    heads.appendChild(h);
    q.head = h;
    setDraw(q, 0);
  });
  svg.appendChild(heads);
  const fit = () => fitStroke(svg, 1.6);
  fit(); addEventListener('resize', fit);
  motif = { list, ring, ringLen };
  if (reduce) { drawMotif(1, 0); return; }
  // Startet von allein, sobald das Ornament zu gut einem Drittel im Bild ist – ganz ohne weiteres Scrollen.
  // Verlässt es das Bild ganz, zeichnet es sich beim nächsten Mal neu.
  new IntersectionObserver(es => es.forEach(e => {
    if (e.intersectionRatio >= 0.35 && !motifRun) startMotif();
    else if (!e.isIntersecting && motifRun && !motifPlaying) { motifRun = false; $('#motifDraw').classList.remove('done'); drawMotif(0, 0); }
  }), { threshold: [0, 0.35] }).observe(svg);
});
let motifRun = false, motifPlaying = false;
function startMotif() {
  motifRun = motifPlaying = true;
  $('#motifDraw').classList.remove('done');
  motifStart = performance.now();
  requestAnimationFrame(playMotif);
}
function drawMotif(m, rot) {
  $('#motifDraw').style.setProperty('--mr', rot.toFixed(2));
  motif.ring.style.strokeDashoffset = motif.ringLen * (1 - clamp(m * 1.4));
  motif.list.forEach(q => {
    const local = clamp((m - q.k * 0.45) / 0.55);
    setDraw(q, local);
    q.head.style.strokeDashoffset = q.hl - local * q.len;
    q.head.style.opacity = local > 0 && local < 1 ? 1 : 0;
  });
}
function playMotif(now) {
  const k = clamp((now - motifStart) / MOTIF_DUR);
  const e = k < .5 ? 2 * k * k : 1 - Math.pow(-2 * k + 2, 2) / 2; // weich an- und auslaufen
  drawMotif(e, e * 15);
  if (k < 1) requestAnimationFrame(playMotif);
  else { motifPlaying = false; $('#motifDraw').classList.add('done'); }
}

// ---------- Scroll-Szenen
const reveal = $('#reveal'), revImgs = $$('.rv-img'), caps = $$('.cap'), dots = $$('.dots i');
const gallery = $('#features'), track = $('#track'), bar = $('#trackBar');
const progressOf = sec => { const r = sec.getBoundingClientRect(); return clamp(-r.top / (r.height - innerHeight)); };

function sizeGallery() {
  if (innerWidth <= 760) { gallery.style.height = ''; return; }
  const extra = track.scrollWidth - innerWidth;
  gallery.style.height = (innerHeight + Math.max(0, extra) * 1.1) + 'px';
}
addEventListener('resize', () => { sizeGallery(); onScroll(); });
addEventListener('load', sizeGallery);
sizeGallery();

let ticking = false;
const heroInner = $('#heroInner'), heroDraw = $('#heroDraw'), sbar = $('#scrollbar');
const slides = $$('.slide');
function onScroll() {
  ticking = false;
  nav.classList.toggle('solid', scrollY > 30);
  sbar.style.transform = `scaleX(${clamp(scrollY / (document.documentElement.scrollHeight - innerHeight))})`;

  // Bühne: Inhalt gleitet langsamer weg und blendet aus, das Muster zoomt leicht
  if (!reduce && scrollY < innerHeight * 1.2) {
    const h = scrollY / innerHeight;
    heroInner.style.transform = `translateY(${h * 140}px) scale(${1 - h * 0.08})`;
    heroInner.style.opacity = 1 - h * 1.2;
    heroDraw.style.transform = `scale(${1 + h * 0.12})`;
  }

  // Produkt: drei Folien, jede zoomt beim Scrollen leicht
  const p = progressOf(reveal);
  const step = Math.min(2, Math.floor(p * 3));
  revImgs.forEach((im, i) => im.classList.toggle('on', i === step));
  caps.forEach((c, i) => c.classList.toggle('on', i === step));
  dots.forEach((d, i) => d.classList.toggle('on', i === step));
  reveal.dataset.step = step;
  if (!reduce) reveal.querySelector('.reveal-stage').style.setProperty('--lp', (p * 3 - step).toFixed(3));

  // Funktionen: Spur fährt quer (bei Arabisch von rechts nach links), die mittlere Folie ist vorn
  if (innerWidth > 760) {
    const g = progressOf(gallery);
    const extra = Math.max(0, track.scrollWidth - innerWidth);
    track.style.transform = `translateX(${(lang === 'ar' ? 1 : -1) * g * extra}px)`;
    bar.style.transform = `scaleX(${g})`;
    if (!reduce) slides.forEach(s => {
      const r = s.getBoundingClientRect();
      const off = (r.left + r.width / 2 - innerWidth / 2) / innerWidth;
      s.style.setProperty('--d', Math.min(1, Math.abs(off) * 1.3).toFixed(3));
      s.style.setProperty('--sx', (off * -60).toFixed(1));
    });
  }

  updateStatement();
}
addEventListener('scroll', () => { if (!ticking) { ticking = true; requestAnimationFrame(onScroll); } }, { passive: true });

// ---------- Handy: Punkte unter den wischbaren Folien
{
  const box = $('#slideDots');
  box.innerHTML = slides.map(() => '<i></i>').join('');
  const dotsEl = [...box.children];
  const near = () => {
    let best = 0, bd = 1e9;
    slides.forEach((s, i) => { const r = s.getBoundingClientRect(), d = Math.abs(r.left + r.width / 2 - innerWidth / 2); if (d < bd) { bd = d; best = i; } });
    return best;
  };
  const mark = () => { const n = near(); dotsEl.forEach((d, i) => d.classList.toggle('on', i === n)); };
  track.addEventListener('scroll', mark, { passive: true });
  addEventListener('resize', mark);
  dotsEl.forEach((d, i) => d.addEventListener('click', () => slides[i].scrollIntoView({ behavior: reduce ? 'auto' : 'smooth', inline: 'center', block: 'nearest' })));
  mark();
}

// ---------- Leitsatz: Wort für Wort
const st = $('#statement');
let words = [];
function splitStatement() {
  const tmp = document.createElement('div');
  tmp.innerHTML = t('statement');
  const parts = [];
  tmp.childNodes.forEach(n => {
    const hl = n.nodeType === 1;
    n.textContent.split(/(\s+)/).forEach(w => parts.push(w.trim() ? `<span class="${hl ? 'hl' : ''}">${w}</span>` : w));
  });
  st.innerHTML = parts.join('');
  words = [...st.querySelectorAll('span')];
}
function updateStatement() {
  const r = st.getBoundingClientRect();
  const k = reduce ? 1 : clamp((innerHeight * 0.9 - r.top) / (r.height + innerHeight * 0.12));
  const n = Math.round(k * words.length);
  words.forEach((w, i) => w.classList.toggle('on', i < n));
}

// ---------- Goldstaub auf der Bühne (pausiert außerhalb des Bildes)
{
  const cv = $('#dust'), cx = cv.getContext('2d');
  let parts = [], run = true, W = 0, H = 0;
  const dpr = Math.min(devicePixelRatio, 2);
  const size = () => {
    W = cv.clientWidth; H = cv.clientHeight; cv.width = W * dpr; cv.height = H * dpr; cx.setTransform(dpr, 0, 0, dpr, 0, 0);
    parts = Array.from({ length: Math.round(Math.min(70, W / 18)) }, () => ({
      x: Math.random() * W, y: Math.random() * H, r: Math.random() * 1.6 + 0.4,
      vy: -(Math.random() * 0.25 + 0.06), vx: (Math.random() - 0.5) * 0.12, ph: Math.random() * 6.28,
    }));
  };
  size();
  addEventListener('resize', size);
  new IntersectionObserver(([e]) => { run = e.isIntersecting; if (run) requestAnimationFrame(tick); }).observe(cv);
  function tick(now) {
    if (!run || reduce) return;
    cx.clearRect(0, 0, W, H);
    for (const p of parts) {
      p.x += p.vx; p.y += p.vy;
      if (p.y < -5) { p.y = H + 5; p.x = Math.random() * W; }
      const a = 0.25 + 0.55 * (0.5 + 0.5 * Math.sin(now / 900 + p.ph));
      cx.beginPath(); cx.arc(p.x, p.y, p.r, 0, 6.283);
      cx.fillStyle = `rgba(243, 209, 138, ${a.toFixed(2)})`;
      cx.shadowColor = 'rgba(232,160,78,.8)'; cx.shadowBlur = 6;
      cx.fill();
    }
    requestAnimationFrame(tick);
  }
}

// ---------- Karten neigen sich zur Maus
if (!reduce && matchMedia('(hover: hover)').matches) {
  $$('.duo figure, .mini').forEach(el => {
    el.classList.add('tilt');
    el.addEventListener('pointermove', e => {
      const r = el.getBoundingClientRect();
      const x = (e.clientX - r.left) / r.width, y = (e.clientY - r.top) / r.height;
      el.style.transform = `perspective(900px) rotateY(${(x - 0.5) * 8}deg) rotateX(${(0.5 - y) * 8}deg) translateY(-4px)`;
      el.style.setProperty('--mx', x * 100 + '%');
      el.style.setProperty('--my', y * 100 + '%');
    });
    el.addEventListener('pointerleave', () => { el.style.transform = ''; });
  });
}

// ---------- Symbole zeichnen sich: Länge jedes Strichs auf 1 normieren
$$('.mini svg *').forEach(s => s.setAttribute('pathLength', '1'));

// ---------- Zahlen zählen hoch
{
  const co = new IntersectionObserver((es) => es.forEach(e => {
    if (!e.isIntersecting) return;
    co.unobserve(e.target);
    const el = e.target, to = +el.dataset.count, t0 = performance.now();
    (function step(now) {
      const k = reduce ? 1 : clamp((now - t0) / 1400);
      el.textContent = Math.round(to * (1 - Math.pow(1 - k, 3)));
      if (k < 1) requestAnimationFrame(step);
    })(t0);
  }), { threshold: 0.6 });
  $$('[data-count]').forEach(el => co.observe(el));
}

// ---------- Aktiver Menüpunkt
{
  const map = new Map($$('.links a').map(a => [a.getAttribute('href').slice(1), a]));
  const so = new IntersectionObserver(es => es.forEach(e => {
    const a = map.get(e.target.id);
    if (a && e.isIntersecting) { map.forEach(x => x.classList.remove('active')); a.classList.add('active'); }
  }), { rootMargin: '-45% 0px -50% 0px' });
  map.forEach((a, id) => { const s = document.getElementById(id); if (s) so.observe(s); });
}


// ---------- "Warum Bilal": Akkordeon, ein Titel öffnet seinen Text direkt darunter
{
  const items = $$('.acc-item');
  const set = (it, open) => {
    it.classList.toggle('open', open);
    it.querySelector('.acc-head').setAttribute('aria-expanded', open);
  };
  items.forEach(it => it.querySelector('.acc-head').addEventListener('click', () => {
    const open = !it.classList.contains('open');
    items.forEach(o => set(o, o === it && open)); // nur einer offen, bleibt übersichtlich
    if (open) setTimeout(() => {
      const r = it.getBoundingClientRect();
      if (r.top < 70 || r.top > innerHeight * 0.6) scrollTo({ top: scrollY + r.top - 80, behavior: reduce ? 'auto' : 'smooth' });
    }, 380);
  }));
  // "Geschichte des Azan" im Menü: Abschnitt öffnen bei "Wer war Bilal?"
  document.addEventListener('click', e => {
    const l = e.target.closest('[data-open-acc]');
    if (l) items.forEach((o, k) => set(o, k === +l.dataset.openAcc));
  });
}

// ---------- Bestellknöpfe: Bestellseite in der Sprache der Webseite öffnen
{
  const set = () => document.querySelectorAll('[data-order]').forEach(a => { a.href = a.href.split('?')[0] + '?l=' + lang; });
  set(); onLang(set);
  // Der runde Knopf kommt, sobald der große Knopf oben weg ist, und macht Platz, wenn unten wieder einer steht
  const rund = $('#rund'), seen = new Set();
  const io = new IntersectionObserver(es => { es.forEach(e => e.isIntersecting ? seen.add(e.target) : seen.delete(e.target)); rund.classList.toggle('da', !seen.size); });
  $$('.hero-cta [data-order], .big-order').forEach(b => io.observe(b));
}

// ---------- Kontakt: Nachricht an die Zentrale (landet per E-Mail bei Fares), sonst fertige E-Mail
{
  const ZENTRALE = 'https://bilal-zentrale.stretching-reminder-worker.workers.dev/api/contact';
  const form = $('#contactForm'), msg = $('#contactMsg'), wa = $('#waLink');
  const show = k => { msg.dataset.t = k; msg.textContent = t(k); };
  const setWa = () => { wa.href = 'https://wa.me/4915780822788?text=' + encodeURIComponent(t('contact.wamsg')); };
  setWa(); onLang(setWa);
  // Länderauswahl: Flagge + Vorwahl, Ländernamen in der Seitensprache. Die Nummer wird international (+49 …) gesendet.
  const CC = [['DE',49],['AT',43],['CH',41],['NL',31],['BE',32],['FR',33],['GB',44],['DK',45],['SE',46],['NO',47],['IT',39],['ES',34],['TR',90],
    ['EG',20],['SA',966],['AE',971],['QA',974],['KW',965],['BH',973],['OM',968],['JO',962],['LB',961],['SY',963],['IQ',964],['PS',970],
    ['MA',212],['DZ',213],['TN',216],['LY',218],['SD',249],['YE',967],['US',1]];
  const flag = c => String.fromCodePoint(...[...c].map(x => 0x1F1A5 + x.charCodeAt(0)));
  const ccSel = $('#ccSel');
  const fillCc = () => {
    const keep = ccSel.value || 'DE';
    let names; try { names = new Intl.DisplayNames([lang], { type: 'region' }); } catch { names = { of: c => c }; }
    ccSel.innerHTML = CC.map(([c, n]) => `<option value="${c}" data-code="${n}" title="${names.of(c)}">${flag(c)} +${n}</option>`).join('');
    ccSel.value = keep;
    ccSel.setAttribute('aria-label', t('contact.cc'));
  };
  fillCc(); onLang(fillCc);
  // „0157 …“ → „+49 157 …“; wer selbst +… oder 00… tippt, behält seine Vorwahl
  const intlPhone = raw => {
    const s = raw.replace(/[^\d+]/g, '');
    if (!s) return '';
    if (s.startsWith('+')) return '+' + s.slice(1).replace(/\D/g, '');
    if (s.startsWith('00')) return '+' + s.slice(2);
    return '+' + ccSel.selectedOptions[0].dataset.code + s.replace(/^0+/, '');
  };
  form.addEventListener('submit', async e => {
    e.preventDefault();
    const v = n => form[n].value.trim();
    const d = { name: v('name'), email: v('email'), phone: intlPhone(v('phone')), lang };
    if (!/^[^\s@]+@[^\s@]+\.[^\s@]{2,}$/.test(d.email)) return show('notify.bad');
    const btn = form.querySelector('button');
    btn.disabled = true;
    try {
      const r = await fetch(ZENTRALE, { method: 'POST', headers: { 'content-type': 'application/json' }, body: JSON.stringify(d) });
      if (!r.ok) throw new Error(r.status);
      form.reset(); ccSel.value = 'DE';
      show('contact.ok');
    } catch {
      const subj = encodeURIComponent('Bilal' + (d.name ? ' · ' + d.name : ''));
      const body = encodeURIComponent(`${d.message}\n\n${d.name}\n${d.email}\n${d.phone}`);
      location.href = `mailto:ing.fares.badawi@gmail.com?subject=${subj}&body=${body}`;
      show('contact.mail');
    }
    btn.disabled = false;
  });
}

// ---------- Bilder per Klick vergrößern
{
  const box = document.createElement('div');
  box.className = 'lightbox';
  box.innerHTML = '<img alt=""><button aria-label="×">×</button>';
  document.body.appendChild(box);
  const big = box.querySelector('img');
  const close = () => box.classList.remove('open');
  box.onclick = close;
  addEventListener('keydown', e => { if (e.key === 'Escape') close(); });
  const hint = '<span class="zoom-hint" aria-hidden="true"><svg viewBox="0 0 24 24"><circle cx="11" cy="11" r="6"/><path d="M20 20l-4.5-4.5M11 8v6M8 11h6"/></svg></span>';
  $$('.life-grid .frame').forEach(f => f.insertAdjacentHTML('beforeend', hint));
  $$('.life-grid img, .slide img, .duo img, .gift img, .inbox img').forEach(img => {
    img.classList.add('zoomable');
    img.addEventListener('click', e => {
      e.stopPropagation();
      big.src = img.currentSrc || img.src;
      big.style.background = img.closest('.life-grid') ? '' : 'radial-gradient(ellipse at 50% 40%, #241c13, #070808 70%)';
      box.classList.add('open');
    });
  });
}

// ---------- Aufbau und Handy: laufen nur, solange man sie sieht
function loop(el, steps) { // steps: [[Klasse an/aus, Dauer], …]
  let tm = 0, k = 0, seen = false, manual = false;
  const go = () => { clearTimeout(tm); if (!seen || manual) return; const [fn, ms] = steps[k]; k = (k + 1) % steps.length; fn(); tm = setTimeout(go, ms); };
  new IntersectionObserver(([e]) => { const s = e.isIntersecting; if (s === seen) return; seen = s; clearTimeout(tm); if (s) { k = 0; go(); } }, { threshold: 0.35 }).observe(el);
  return () => { manual = true; clearTimeout(tm); };
}
{
  const b = $('#build'), btn = $('#buildBtn');
  const set = zu => { b.classList.toggle('zu', zu); btn.firstElementChild.textContent = t(zu ? 'in.open' : 'in.close'); };
  onLang(() => set(b.classList.contains('zu')));
  const halt = reduce ? () => {} : loop(b, [[() => set(false), 3600], [() => set(true), 4600]]);
  btn.onclick = () => { halt(); set(!b.classList.contains('zu')); };
  // Handy: Tippen auf ▶ in der App, die Uhr ruft den Azan
  const d = $('#duett'), c = (...k) => () => { d.className = d.className.replace(/ ?(tippt|ruft)/g, ''); d.classList.add(...k); };
  if (reduce) d.classList.add('ruft');
  else loop(d, [[c(), 1900], [c('tippt'), 650], [c('ruft'), 4800], [c('ruft', 'tippt'), 650]]);
}

// ---------- Drei Schritte: immer nur eine Szene spielt, die anderen zeigen ihr Endbild
{
  const cards = $$('.setup .steps li'), seen = new Set(), PH = [[900, 1900, 2600], [900, 1900, 1400, 2900, 3200, 3000], [1500, 700, 4600]];
  const show = (c, p) => { c.dataset.p = p; };
  cards.forEach((c, i) => show(c, PH[i].length - 1));
  if (!reduce) {
    let cur = -1, tm = 0;
    const play = p => {
      clearTimeout(tm);
      if (!seen.has(cards[cur])) return next();
      show(cards[cur], p); tm = setTimeout(() => p < PH[cur].length - 1 ? play(p + 1) : next(), PH[cur][p]);
    };
    const next = () => {
      if (cur >= 0) cards[cur].classList.remove('dran');
      if (!seen.size) { cur = -1; return; }
      do cur = (cur + 1) % cards.length; while (!seen.has(cards[cur]));
      cards[cur].classList.add('dran'); play(0);
    };
    const o = new IntersectionObserver(es => { es.forEach(e => e.isIntersecting ? seen.add(e.target) : seen.delete(e.target)); if (cur < 0 && seen.size) next(); }, { threshold: 0.6 });
    cards.forEach(c => o.observe(c));
  }
}

// ---------- Schachtel: Bilal dreht sich heraus (48 Ansichten aus dem 3D-Modell), beim nächsten Mal in der anderen Farbe
{
  const b = $('#unboxStage'), cv = b.querySelector('canvas'), cx = cv.getContext('2d'), ruhe = b.querySelector('.raus img');
  const V = '?v=202612312330', N = 48, W = 560, H = 340, cache = {};
  let n = 0, lauf = 0, farbe = 'weiss';
  const pfad = (art, f) => `assets/img/${art}-${f}${lang === 'ar' ? '' : '-' + lang}.webp${V}`;
  const lade = src => cache[src] ||= new Promise(ok => { const i = new Image(); i.onload = () => ok(i); i.onerror = () => { delete cache[src]; ok(null); }; i.src = src; });
  const holen = f => Promise.all([lade(pfad('dreh', f)), lade(pfad('raus', f))]);
  const play = async () => {
    const id = ++lauf, f = n++ % 2 ? 'schwarz' : 'weiss';
    const [streifen, bild] = await holen(f);
    if (id !== lauf) return;
    farbe = f; if (bild) ruhe.src = bild.src;
    b.classList.remove('auf', 'da'); void b.offsetWidth; b.classList.add('auf');
    if (reduce || !streifen) { b.classList.add('da'); return; }
    let alt = -1; const start = performance.now() + 1700, dauer = 3400;
    const zeichne = jetzt => {
      if (id !== lauf) return;
      const p = Math.min(1, Math.max(0, (jetzt - start) / dauer)), k = Math.round((1 - p) ** 2 * N) % N;
      if (k !== alt) { alt = k; cx.clearRect(0, 0, W, H); cx.drawImage(streifen, k % 8 * W, (k >> 3) * H, W, H, 0, 0, W, H); }
      if (p < 1) requestAnimationFrame(zeichne); else { b.classList.add('da'); holen(f === 'weiss' ? 'schwarz' : 'weiss'); }
    };
    requestAnimationFrame(zeichne);
  };
  b.onclick = play;
  onLang(() => { if (ruhe.src) lade(pfad('raus', farbe)).then(i => { if (i) ruhe.src = i.src; }); });
  new IntersectionObserver(([e], o) => { if (e.isIntersecting) { o.disconnect(); holen('weiss'); } }, { rootMargin: '900px 0px' }).observe(b);
  new IntersectionObserver(([e], o) => { if (e.isIntersecting) { o.disconnect(); play(); } }, { threshold: 0.55 }).observe(b);
}

// ---------- Simulator erst laden, wenn man in die Nähe scrollt
const stage = $('#simStage');
new IntersectionObserver(([e], o) => {
  if (!e.isIntersecting) return;
  o.disconnect();
  import('./viewer.js?v=202612292200').then(m => m.start(stage, { t, onLang, lang: () => lang }));
}, { rootMargin: '700px 0px' }).observe(stage);

setLang(lang);
