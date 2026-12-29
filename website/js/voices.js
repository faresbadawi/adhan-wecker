// Muezzin wählen: Fenster mit Suche, Ländern und Hörprobe, aufgebaut wie die Azan-Bibliothek der Bilal-App
const norm = s => String(s || '').toLowerCase().normalize('NFKD').replace(/[\u0300-\u036f\u064b-\u065f]/g, '')
  .replace(/[أإآ]/g, 'ا').replace(/ة/g, 'ه').replace(/ى/g, 'ي');
const flag = c => (c && c.length === 2 ? String.fromCodePoint(...[...c.toUpperCase()].map(x => 0x1f1a5 + x.charCodeAt(0))) : '');
const dur = s => Math.floor(s / 60) + ':' + String(s % 60).padStart(2, '0');
const PLAY = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M8 5v14l11-7z"/></svg>', STOP = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M7 7h10v10H7z"/></svg>';

export function startVoices(base, i18n, onPick, onListen) {
  let voices = [], sel = 'alafasy', filter = 'all', playing = '';
  const btn = document.getElementById('voiceBtn'), label = document.getElementById('voiceName');
  const name = (v, l = i18n.lang()) => (v.name && (v.name[l] || v.name.en || v.name.ar)) || v.id;
  const place = v => (v.place && (v.place[i18n.lang()] || v.place.en || v.place.ar)) || '';
  const country = c => { try { return c ? new Intl.DisplayNames([i18n.lang()], { type: 'region' }).of(c) : i18n.t('sim.other'); } catch { return c; } };
  const voice = () => voices.find(v => v.id === sel);

  const dlg = document.createElement('dialog');
  dlg.className = 'voc';
  dlg.innerHTML = '<div class="voc-in"><header><h3></h3><button type="button" class="voc-x">×</button></header><input type="search" autocomplete="off"><div class="voc-chips"></div><div class="voc-list"></div></div>';
  document.body.append(dlg);
  const [title, x, input, chips, list] = ['h3', '.voc-x', 'input', '.voc-chips', '.voc-list'].map(s => dlg.querySelector(s));
  const probe = new Audio();
  const stop = () => { probe.pause(); playing = ''; list.querySelectorAll('.voc-play.on').forEach(b => { b.classList.remove('on'); b.innerHTML = PLAY; }); };
  probe.onended = probe.onerror = stop;

  function showButton() {
    const v = voice();
    if (!v) return;
    label.textContent = name(v);
    btn.querySelector('i').textContent = flag(v.country);
  }
  const pass = (v, f) => f === 'all' || (f === 'fajr' ? !!(v.files && v.files.f) : f === 'h' ? !!v.h : v.country === f);
  function drawChips() {
    const cc = {};
    for (const v of voices) if (v.country) cc[v.country] = (cc[v.country] || 0) + 1;
    const all = [['all', i18n.t('voc.all'), voices.length], ['fajr', i18n.t('voc.fajr'), voices.filter(v => pass(v, 'fajr')).length], ['h', i18n.t('voc.h'), voices.filter(v => pass(v, 'h')).length],
      ...Object.entries(cc).sort((a, b) => b[1] - a[1]).map(([c, n]) => [c, flag(c) + ' ' + country(c), n])];
    chips.textContent = '';
    for (const [f, text, n] of all) {
      if (!n) continue;
      const b = document.createElement('button');
      b.type = 'button'; b.className = f === filter ? 'on' : ''; b.setAttribute('aria-pressed', f === filter);
      b.append(text + ' '); const s = document.createElement('small'); s.textContent = n; b.append(s);
      b.onclick = () => {
        filter = f; list.scrollTop = 0;
        for (const o of chips.children) { o.classList.toggle('on', o === b); o.setAttribute('aria-pressed', o === b); }
        drawList();
      };
      chips.append(b);
    }
  }
  function row(v) {
    const r = document.createElement('div');
    r.className = 'voc-row' + (v.id === sel ? ' sel' : '');
    const main = document.createElement('button');
    main.type = 'button'; main.className = 'voc-main'; main.setAttribute('aria-pressed', v.id === sel);
    const f = document.createElement('i'), t = document.createElement('span'), b = document.createElement('b'), s = document.createElement('small');
    f.textContent = flag(v.country) || '◆'; b.textContent = name(v);
    s.textContent = [place(v) || (v.country && country(v.country)), v.files && v.files.n && dur(v.files.n[2])].filter(Boolean).join(' · ');
    t.append(b, s); main.append(f, t);
    main.onclick = () => { sel = v.id; showButton(); dlg.close(); onPick(); };
    const p = document.createElement('button');
    p.type = 'button'; p.className = 'voc-play'; p.setAttribute('aria-label', i18n.t('voc.play') + ': ' + name(v)); p.innerHTML = PLAY;
    if (playing === v.id) { p.classList.add('on'); p.innerHTML = STOP; }
    p.onclick = () => {
      const was = playing; stop(); if (was === v.id) return;
      onListen(); playing = v.id; p.classList.add('on'); p.innerHTML = STOP;
      probe.src = base + v.id + '.mp3'; probe.play().catch(() => { if (playing === v.id) stop(); });
    };
    r.append(main, p);
    return r;
  }
  function drawList() {
    const words = norm(input.value).split(/\s+/).filter(Boolean), groups = new Map(), coll = new Intl.Collator(i18n.lang());
    for (const v of voices) {
      if (!pass(v, filter)) continue;
      const hay = norm([v.id, ...Object.values(v.name || {}), ...Object.values(v.place || {}), v.country, v.country && country(v.country)].join(' '));
      if (!words.every(w => hay.includes(w))) continue;
      const g = v.country || '';
      groups.has(g) ? groups.get(g).push(v) : groups.set(g, [v]);
    }
    list.textContent = '';
    // Länder alphabetisch, Stimmen ohne Land am Ende
    for (const g of [...groups.keys()].sort((a, b) => !a - !b || coll.compare(country(a), country(b)))) {
      const h = document.createElement('h4');
      h.textContent = (flag(g) + ' ' + country(g)).trim();
      list.append(h, ...groups.get(g).sort((a, b) => coll.compare(name(a), name(b))).map(row));
    }
    if (!groups.size) { const p = document.createElement('p'); p.className = 'voc-none'; p.textContent = i18n.t('voc.none'); list.append(p); }
  }
  function texts() {
    title.textContent = i18n.t('voc.title'); input.placeholder = i18n.t('voc.search');
    input.setAttribute('aria-label', i18n.t('voc.search')); x.setAttribute('aria-label', i18n.t('voc.close')); dlg.setAttribute('aria-label', i18n.t('voc.title'));
    showButton();
  }
  btn.onclick = () => {
    if (!voices.length) { load(); return; }
    input.value = ''; filter = 'all'; drawChips(); drawList();
    dlg.showModal(); document.documentElement.classList.add('voc-open');
    title.tabIndex = -1; title.focus(); // nicht sofort die Handytastatur öffnen
    const cur = list.querySelector('.sel');
    list.scrollTop = cur ? cur.offsetTop - list.offsetTop - 90 : 0;
  };
  x.onclick = () => dlg.close();
  dlg.onclick = e => { if (e.target === dlg) dlg.close(); };
  dlg.onclose = () => { stop(); document.documentElement.classList.remove('voc-open'); };
  input.oninput = () => { list.scrollTop = 0; drawList(); };
  const load = () => fetch(base + 'library.json').then(r => r.json()).then(d => { voices = d.voices || []; showButton(); }).catch(() => {});
  load(); texts(); i18n.onLang(texts);
  return { voice, name, id: () => sel };
}
