// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Woggle Drum - browser UI. META (parameters, engines, kits) is generated from the plugin's own tables by
// web/dump_meta.cpp; the sound is the plugin's engine compiled to WebAssembly (web/wd_web.cpp).
const { h, knob, select, clamp } = UI;
const SPECS = META.params, IDX = {}; SPECS.forEach((s, i) => IDX[s.id] = i);
const U = { Percent: 0, Hz: 1, Time: 2, Semitones: 3, Ratio: 4, Integer: 5, Toggle: 6, Bipolar: 7, Decibels: 8, Milliseconds: 9, Width: 10, Choice: 11, Note: 12, Pan: 13, Depth: 14 };
const SLOTS = META.padParams, NSLOT = SLOTS.length, ENGINES = META.engines, PADS = META.pads;
const FAM = ['BRAIDS', 'PLAITS', 'PEAKS'], FAMCOL = ['#ef8a62', '#f2c25c', '#8fb8e8'];
const SRCCOL = ['#9d95ad', '#9ad0c2', '#7fc4d8', '#b5e08a', '#f26a8d', '#d0c3e8', '#f2c25c', '#e592a2'];
const eng = new UI.Engine(WASM, WORKLET);
const KEY = 'woggledrum-state-v1', UKEY = 'woggledrum-user-patches-v1';
const vals = SPECS.map((s) => s.def);
let kitIdx = 0, view = 1, selPad = 0, kitDirty = false; let voiceName = Array(16).fill('');
const saved = UI.store.get(KEY, null);
// a state saved before TRIG (1.2.0) lacks the 16 "<pad>_trig" values: take the rest in order
if (saved && saved.vals && saved.vals.length === vals.length - 16) { const old = saved.vals.slice(); saved.vals = SPECS.map((s) => s.id.endsWith('_trig') ? s.def : old.shift()); }
if (saved && saved.vals && saved.vals.length === vals.length) { saved.vals.forEach((v, i) => vals[i] = v); kitIdx = saved.kit || 0; view = saved.view ?? 1; selPad = saved.sel || 0; kitDirty = !!saved.dirty; if (Array.isArray(saved.voices) && saved.voices.length === 16) voiceName = saved.voices; }
let saveT = 0; const persist = () => { clearTimeout(saveT); saveT = setTimeout(() => UI.store.set(KEY, { vals, kit: kitIdx, view, sel: selPad, dirty: kitDirty, voices: voiceName }), 400); };
const pid = (pad, suffix) => IDX[PADS[pad].key + '_' + suffix];
const slotIdx = (pad, slot) => pid(pad, SLOTS[slot].suffix);
const cvSrcIdx = (pad, slot) => IDX[PADS[pad].key + '_' + SLOTS[slot].suffix + '_cvs'];
const cvDepIdx = (pad, slot) => IDX[PADS[pad].key + '_' + SLOTS[slot].suffix + '_cvd'];
const padEngine = (pad) => clamp(Math.round(vals[slotIdx(pad, 0)]), 0, ENGINES.length - 1);
const padColor = (pad) => FAMCOL[ENGINES[padEngine(pad)].family];
// TRIG: a pad's own gate source (0 off, WB CLOCK, WB BURST, LFO 1, LFO 2) and the scope colour of each
const TRIG_SRC = [0, 5, 4, 6, 7], TRIG_SHORT = ['--', 'CLK', 'BRST', 'LFO1', 'LFO2'];
const padTrig = (pad) => clamp(Math.round(vals[pid(pad, 'trig')]), 0, 4);
function setTrig(pad, t) { setParam(pid(pad, 'trig'), t); bigPads[pad].update(); buildStrip(pad); if (pad === selPad) buildEdit(); drawRoutes(); UI.setHint(PADS[pad].name.toUpperCase() + (t ? ' TRIG <- ' + SPECS[pid(pad, 'trig')].choices[t] : ' TRIG OFF')); }
const noteName = (n) => UI.noteName(Math.round(n), -2);

const fmt = (s) => (v) => {
  switch (s.unit) {
    case U.Hz: return v < 1 ? v.toFixed(2) + ' Hz' : v < 20 ? v.toFixed(1) + ' Hz' : Math.round(v) + ' Hz';
    case U.Integer: return String(Math.round(v));
    case U.Toggle: return v >= .5 ? 'ON' : 'OFF';
    case U.Choice: return s.choices ? s.choices[clamp(Math.round(v), 0, s.choices.length - 1)] : String(Math.round(v));
    case U.Note: { const n = Math.round(v), c = Math.round((v - n) * 100); return noteName(n) + (c ? (c > 0 ? ' +' : ' ') + c + 'c' : ''); }
    case U.Pan: { const p = Math.round(Math.abs(v) * 100); return p === 0 ? 'C' : p + (v < 0 ? ' L' : ' R'); }
    case U.Bipolar: case U.Depth: return (v > 0 ? '+' : '') + Math.round(v * 100) + '%';
    default: return Math.round(v * 100) + '%';
  }
};
const stepped = (s) => s.unit === U.Integer || s.unit === U.Choice || s.unit === U.Toggle;

// ---------- parameters
const ctls = {};   // param index -> [controls]
function setParam(i, v, fromUser = true) {
  vals[i] = v; eng.call('set_param', i, v);
  (ctls[i] || []).forEach((c) => { if (!fromUser || (c.get && c.get() !== v)) c.set(v); });
  if (fromUser) { kitDirty = true; drawKitName(); }
  persist();
}
function kn(i, { label, size = 46, color, cls } = {}) {
  const s = SPECS[i];
  const el = knob({ label: label ?? s.knob, min: s.min, max: s.max, centre: s.centre, step: stepped(s) ? 1 : 0, value: vals[i], def: s.def, size, color,
    fmt: fmt(s), bipolar: s.min < 0 && s.max > 0, hint: s.name, cls, onChange: (v) => setParam(i, v) });
  (ctls[i] = ctls[i] || []).push(el);
  el.addEventListener('contextmenu', (e) => { e.preventDefault(); cvMenu(e, i); });
  return el;
}
function sel(i, cls) {
  const s = SPECS[i]; const el = select(s.choices, Math.round(vals[i]), (v) => setParam(i, v), cls);
  el.title = s.name; (ctls[i] = ctls[i] || []).push(el); return el;
}
function dropCtls(root) {   // forget controls that were removed with a rebuilt view
  for (const k in ctls) ctls[k] = ctls[k].filter((c) => !(c instanceof Node) || !root.contains(c));
}

// ---------- menus (engine / CV)
let menuEl = null;
function closeMenu() { if (menuEl) { menuEl.remove(); menuEl = null; } }
window.addEventListener('pointerdown', (e) => { if (menuEl && !menuEl.contains(e.target)) closeMenu(); });
function showMenu(x, y, items) {
  closeMenu();
  menuEl = h('div', { class: 'menu' }, items.map((it) => it.head ? h('div', { class: 'mh' }, it.head)
    : h('div', { class: 'mi' + (it.tick ? ' tick' : ''), onclick: () => { closeMenu(); it.do(); } }, it.label)));
  document.body.append(menuEl);
  const r = menuEl.getBoundingClientRect();
  menuEl.style.left = Math.min(x, innerWidth - r.width - 8) + 'px';
  menuEl.style.top = Math.min(y, innerHeight - r.height - 8) + 'px';
}
function engineItems(pad) {
  const cur = padEngine(pad), items = [{ head: PADS[pad].name.toUpperCase() + '  //  ENGINE' }];
  FAM.forEach((f, fi) => { items.push({ head: f }); ENGINES.forEach((e, i) => { if (e.family === fi) items.push({ label: e.short, tick: i === cur, do: () => setEngine(pad, i) }); }); });
  const tc = padTrig(pad); items.push({ head: 'TRIGGER  //  PLAYS THE PAD ON ITS OWN' });
  SPECS[pid(pad, 'trig')].choices.forEach((n, t) => items.push({ label: t ? n : 'OFF  (sequencer / MIDI only)', tick: t === tc, do: () => setTrig(pad, t) }));
  items.push({ head: 'VOICE' }, { label: 'Voice presets...  ›', do: () => { const r = (bigPads[pad] || document.body).getBoundingClientRect(); voiceMenu(pad, r.left + 20, r.top + 20); } });
  return items;
}
function cvMenu(e, i) {
  const s = SPECS[i]; if (s.pad < 0 || !SLOTS[s.slot] || !SLOTS[s.slot].mod) return;
  const si = cvSrcIdx(s.pad, s.slot), di = cvDepIdx(s.pad, s.slot), cur = Math.round(vals[si]);
  const items = [{ head: s.name.toUpperCase() + '  //  CV IN' }];
  META.sources.forEach((n, k) => items.push({ label: k ? n : 'NONE', tick: k === cur, do: () => { setParam(si, k); refreshCv(); } }));
  items.push({ head: 'DEPTH' });
  [-1, -0.5, -0.25, 0.25, 0.5, 0.75, 1].forEach((d) => items.push({ label: (d > 0 ? '+' : '') + Math.round(d * 100) + '%', tick: Math.abs(vals[di] - d) < .01, do: () => setParam(di, d) }));
  showMenu(e.clientX, e.clientY, items);
}
function setEngine(pad, e) {
  setParam(slotIdx(pad, 0), e); eng.call('hit', pad, 0.85);
  rebuildPad(pad);
  UI.setHint(PADS[pad].name.toUpperCase() + ' <- ' + ENGINES[e].name);
}

// ---------- voice presets: a pad's engine, controls and CV routings, without LEVEL and PAN (your mix stays).
// Factory voices: every voice of the factory kits. Yours: kept in this browser; .wdvoice files are shared with the plugin.
const VKEY = 'woggledrum-user-voices-v1';
let userVoices = UI.store.get(VKEY, []);
function captureVoice(pad) {
  const v = {};
  SLOTS.forEach((sl, k) => { if (k === 0 || sl.suffix === 'level' || sl.suffix === 'pan' || sl.suffix === 'trig') return;
    v[sl.suffix] = vals[slotIdx(pad, k)]; if (sl.mod) { v[sl.suffix + '_cvs'] = vals[cvSrcIdx(pad, k)]; v[sl.suffix + '_cvd'] = vals[cvDepIdx(pad, k)]; } });
  return { engine: ENGINES[padEngine(pad)].name, v };
}
function applyVoice(pad, voice, name) {
  const e = ENGINES.findIndex((x) => x.name === voice.engine); if (e < 0) { UI.setHint('UNKNOWN ENGINE IN THAT VOICE'); return; }
  const l = []; const put = (i, x) => { vals[i] = x; l.push(['set_param', [i, x]]); };
  SLOTS.forEach((sl, k) => { if (sl.suffix === 'level' || sl.suffix === 'pan' || sl.suffix === 'trig') return;
    const def = SPECS[slotIdx(pad, k)].def;
    put(slotIdx(pad, k), k === 0 ? e : (sl.suffix in voice.v ? voice.v[sl.suffix] : META.padParams[k] && sl.suffix in voice.v ? voice.v[sl.suffix] : genericDef(k, def)));
    if (sl.mod) { put(cvSrcIdx(pad, k), voice.v[sl.suffix + '_cvs'] ?? 0); put(cvDepIdx(pad, k), voice.v[sl.suffix + '_cvd'] ?? 0.5); } });
  eng.batch(l); voiceName[pad] = name; kitDirty = true; drawKitName();
  for (const k in ctls) ctls[k].forEach((c) => c.set && c.set(vals[k]));
  rebuildPad(pad); eng.call('hit', pad, 0.85); persist(); UI.setHint(PADS[pad].name.toUpperCase() + ' <- ' + name);
}
// a control a voice doesn't mention is at its neutral value (as in the plugin: the parameter table's generic default)
const GENERIC = { level: .8, pan: 0, b_pitch: 48, b_timbre: .5, b_color: .5, b_atk: 0, b_dec: 7, b_adfm: 0, b_adtim: 0, b_adcol: 0, b_advca: 0, b_bits: 6, b_rate: 6, b_sign: 0, b_drift: 0,
  pl_note: 48, pl_harm: .5, pl_timbre: .5, pl_morph: .5, pl_fm: 0, pl_tmod: 0, pl_mmod: 0, pl_decay: .5, pl_colour: .5, pl_out: 0, pk_1: .5, pk_2: .5, pk_3: .5, pk_4: .5 };
const genericDef = (k, fallback) => SLOTS[k].suffix in GENERIC ? GENERIC[SLOTS[k].suffix] : fallback;
const xmlEsc = (s) => String(s).replace(/&/g, '&amp;').replace(/"/g, '&quot;').replace(/</g, '&lt;');
function download(name, text) { const a = h('a', { href: URL.createObjectURL(new Blob([text], { type: 'application/xml' })), download: name }); document.body.append(a); a.click(); a.remove(); }
function saveVoice(pad) {
  const name = (prompt('Name for this ' + PADS[pad].name.toUpperCase() + ' voice:', voiceName[pad] && !voiceName[pad].includes('//') ? voiceName[pad] : 'MY ' + PADS[pad].name.toUpperCase()) || '').trim().toUpperCase().slice(0, 40);
  if (!name) return;
  const entry = Object.assign({ name }, captureVoice(pad)); const j = userVoices.findIndex((u) => u.name === name);
  if (j >= 0) { if (!confirm(`A voice called "${name}" already exists. Replace it?`)) return; userVoices[j] = entry; } else userVoices.push(entry);
  UI.store.set(VKEY, userVoices); voiceName[pad] = name; if (pad === selPad) buildEdit(); persist(); UI.setHint('VOICE SAVED: ' + name);
}
function exportVoice(pad) {
  const v = captureVoice(pad), name = voiceName[pad] && !voiceName[pad].includes('//') ? voiceName[pad] : PADS[pad].name.toUpperCase();
  download(name.replace(/[^A-Za-z0-9 _-]/g, '') + '.wdvoice', `<?xml version="1.0" encoding="UTF-8"?>\n\n<WoggleDrumVoice name="${xmlEsc(name)}" version="1" engine="${xmlEsc(v.engine)}">\n`
    + Object.entries(v.v).map(([k, x]) => `  <Param id="${k}" value="${x}"/>`).join('\n') + '\n</WoggleDrumVoice>\n');
}
function importVoice(pad) {
  const inp = h('input', { type: 'file', accept: '.wdvoice,.xml' });
  inp.addEventListener('change', async () => {
    const f = inp.files[0]; if (!f) return; const root = new DOMParser().parseFromString(await f.text(), 'application/xml').documentElement;
    if (root.nodeName !== 'WoggleDrumVoice') { UI.setHint('NOT A WOGGLE DRUM VOICE'); return; }
    const v = {}; root.querySelectorAll('Param').forEach((p) => v[p.getAttribute('id')] = parseFloat(p.getAttribute('value')));
    const entry = { name: (root.getAttribute('name') || f.name.replace(/\.\w+$/, '')).toUpperCase(), engine: root.getAttribute('engine'), v };
    const j = userVoices.findIndex((u) => u.name === entry.name); if (j >= 0) userVoices[j] = entry; else userVoices.push(entry);
    UI.store.set(VKEY, userVoices); applyVoice(pad, entry, entry.name);
  });
  inp.click();
}
function voiceMenu(pad, x, y) {
  const engShort = (n) => { const e = ENGINES.find((q) => q.name === n); return e ? FAM[e.family] + ' ' + e.short : n; };
  const items = [{ head: PADS[pad].name.toUpperCase() + '  //  VOICE PRESETS' },
    { label: 'Save this voice as...', do: () => saveVoice(pad) }, { label: 'Export voice file (.wdvoice)', do: () => exportVoice(pad) }, { label: 'Import voice file...', do: () => importVoice(pad) },
    { head: 'YOUR VOICES' }];
  if (!userVoices.length) items.push({ label: '(none yet)', do: () => {} });
  userVoices.forEach((u, i) => items.push({ label: u.name + '   (' + engShort(u.engine) + ')', tick: u.name === voiceName[pad], do: () => applyVoice(pad, u, u.name) }));
  if (userVoices.length) items.push({ label: 'Delete one of your voices...', do: () => showMenu(x, y, [{ head: 'DELETE A VOICE' }, ...userVoices.map((u, i) => ({ label: u.name, do: () => { if (confirm(`Delete your voice "${u.name}"?`)) { userVoices.splice(i, 1); UI.store.set(VKEY, userVoices); } } }))]) });
  items.push({ head: 'FACTORY VOICES (FROM THE KITS)' });
  const home = META.voices.length ? (() => { const p = pad; return ['KICKS', 'SIDE STICKS', 'SNARES', 'CLAPS', 'SNARES', 'TOMS', 'HATS', 'TOMS', 'HATS', 'TOMS', 'HATS', 'TOMS', 'TOMS', 'CYMBALS', 'TOMS', 'CYMBALS'][p]; })() : '';
  META.voiceCats.forEach((cat) => items.push({ label: cat + (cat === home ? '  ✦' : '') + '  ›', do: () => showMenu(x, y, [{ head: cat }, ...META.voices.filter((v) => v.cat === cat).map((v) => ({ label: v.name + '   (' + engShort(v.engine) + ')', tick: v.name === voiceName[pad], do: () => applyVoice(pad, v, v.name) }))]) }));
  showMenu(x, y, items);
}

// ---------- pad view
const order = [12, 13, 14, 15, 8, 9, 10, 11, 4, 5, 6, 7, 0, 1, 2, 3];
const bigPads = [];
order.forEach((p) => {
  const en = h('div', { class: 'en' }), vel = h('span', {}), tg = h('b', { class: 'trigtag' });
  const b = h('div', { class: 'bigpad' }, h('i', { class: 'led' }), h('div', { class: 'num' }, h('span', {}, String(p + 1).padStart(2, '0'), tg), vel),
    h('div', { class: 'nm' }, PADS[p].name.toUpperCase()), en, h('div', { class: 'nt' }, `${36 + p}  ${noteName(36 + p)}`));
  b.addEventListener('pointerdown', (e) => { if (e.button === 2) return; e.preventDefault(); const r = b.getBoundingClientRect(); const v = clamp(0.4 + 0.6 * (1 - (e.clientY - r.top) / r.height), 0.3, 1); hit(p, v); vel.textContent = 'VEL ' + Math.round(v * 127); selectPad(p); });
  b.addEventListener('contextmenu', (e) => { e.preventDefault(); showMenu(e.clientX, e.clientY, engineItems(p)); });
  let lp = 0; b.addEventListener('touchstart', () => { lp = setTimeout(() => { const r = b.getBoundingClientRect(); showMenu(r.left + 10, r.top + 10, engineItems(p)); }, 600); }, { passive: true });
  b.addEventListener('touchend', () => clearTimeout(lp));
  b.update = () => { b.style.setProperty('--sc', padColor(p)); const e = ENGINES[padEngine(p)]; en.textContent = FAM[e.family] + '  ' + e.short;
    const t = padTrig(p); tg.textContent = t ? TRIG_SHORT[t] : ''; tg.style.color = SRCCOL[TRIG_SRC[t]]; };
  b.update(); b.dataset.pad = p; bigPads[p] = b;
});
const scopeHist = Array.from({ length: 8 }, () => new Float32Array(200));
function scopeEl(src, label = true) {
  const cv = h('canvas'); const el = h('div', { class: 'scope', style: { '--c': SRCCOL[src] } }, cv, label ? h('span', {}, META.sources[src]) : null);
  el.draw = () => {
    const W = cv.width = cv.clientWidth * devicePixelRatio, H = cv.height = cv.clientHeight * devicePixelRatio; if (!W || !H) return;
    const g = cv.getContext('2d'), hist = scopeHist[src], uni = src === 4 || src === 5;
    const top = label ? 16 * devicePixelRatio : 6 * devicePixelRatio, bot = H - 6 * devicePixelRatio, ph = bot - top;
    g.clearRect(0, 0, W, H); g.strokeStyle = 'rgba(255,255,255,.08)'; g.beginPath(); const zy = uni ? bot : top + ph / 2; g.moveTo(0, zy); g.lineTo(W, zy); g.stroke();
    g.strokeStyle = SRCCOL[src]; g.lineWidth = 1.6 * devicePixelRatio; g.shadowColor = SRCCOL[src]; g.shadowBlur = 6; g.beginPath();
    const n = hist.length;
    for (let i = 0; i < n; i++) { const v = hist[i], x = 4 + (W - 8) * i / (n - 1); const y = uni ? bot - clamp(v, 0, 1) * ph : top + ph / 2 - clamp(v, -1.2, 1.2) / 1.2 * ph / 2; i ? g.lineTo(x, y) : g.moveTo(x, y); }
    g.stroke(); g.shadowBlur = 0;
  };
  return el;
}
const allScopes = [];
const padScopes = [1, 2, 3, 4, 5, 6, 7].map((s) => { const e = scopeEl(s); allScopes.push(e); return e; });
const editBox = h('div', { class: 'panel edit' });
const padsView = h('div', { class: 'view' }, h('div', { class: 'padview' },
  h('div', {}, h('div', { class: 'padgrid' }, order.map((p) => bigPads[p])),
    h('div', { class: 'panel cvsrc', style: { '--sc': 'var(--woggle)' } }, h('div', { class: 'pt', style: { marginBottom: '8px' } }, 'CV SOURCES  //  WOGGLE BUG + LFOS'), h('div', { class: 'scopes' }, padScopes))),
  editBox));
const modDots = [];   // {pad, slot, dot, arc, el, size}
function addModDot(el, pad, slot, size) {
  const svg = el.querySelector('svg'), ns = 'http://www.w3.org/2000/svg';
  const arc = document.createElementNS(ns, 'path'); arc.setAttribute('fill', 'none'); arc.setAttribute('stroke-width', '2'); arc.setAttribute('stroke-linecap', 'round');
  const dot = document.createElementNS(ns, 'circle'); dot.setAttribute('r', '3.5'); dot.classList.add('modot');
  svg.append(arc, dot); arc.style.display = dot.style.display = 'none';
  modDots.push({ pad, slot, dot, arc, el, size });
}
function cvRow(pad, slot) {
  const si = cvSrcIdx(pad, slot), di = cvDepIdx(pad, slot);
  const s = h('select', { class: 'cvsel', title: 'CV input: a Woggle Bug or LFO output' }, META.sources.map((n, k) => h('option', { value: k }, k ? 'CV ' + META.sourcesShort[k] : 'CV --')));
  s.value = Math.round(vals[si]);
  const paint = () => { const k = Math.round(vals[si]); s.classList.toggle('on', k > 0); s.style.setProperty('--c', SRCCOL[k]); };
  s.addEventListener('change', () => { setParam(si, +s.value); paint(); });
  s.set = (v) => { s.value = Math.round(v); paint(); }; (ctls[si] = ctls[si] || []).push(s); paint();
  const d = kn(di, { label: '', size: 24, color: '#9ad0c2' });
  return h('div', { class: 'cvrow' }, s, d);
}
function buildEdit() {
  dropCtls(editBox); modDots.splice(0, modDots.length, ...modDots.filter((m) => !editBox.contains(m.el)));
  const p = selPad, e = padEngine(p), info = ENGINES[e], col = padColor(p);
  editBox.style.setProperty('--sc', col); editBox.innerHTML = '';
  const es = h('select', { class: 'sel engsel', style: { color: col, borderColor: col } }, FAM.map((f, fi) => h('optgroup', { label: f }, ENGINES.map((en, i) => [en, i]).filter(([en]) => en.family === fi).map(([en, i]) => h('option', { value: i }, en.name)))));
  es.value = e; es.addEventListener('change', () => setEngine(p, +es.value));
  const tr = padTrig(p), ts = h('select', { class: 'sel trigsel', title: 'TRIG: plays this pad on its own on every Woggle Bug CLOCK or BURST gate, or every LFO cycle (with SQUARE: its rising edge) - with or without the sequencer or MIDI',
    style: { color: tr ? SRCCOL[TRIG_SRC[tr]] : '', borderColor: tr ? SRCCOL[TRIG_SRC[tr]] : '' } }, SPECS[pid(p, 'trig')].choices.map((n, t) => h('option', { value: t }, n)));
  ts.value = tr; ts.addEventListener('change', () => setTrig(p, +ts.value));
  const grid = h('div', { class: 'kgrid' });
  for (const slot of info.full) {
    const i = slotIdx(p, slot), lab = info.labels[slot], panelName = SLOTS[slot].knob;
    const k = kn(i, { label: lab, size: 58, color: col });
    addModDot(k, p, slot, 58);
    grid.append(h('div', { class: 'kcell' }, k, h('div', { class: 'panelname' }, lab !== panelName ? panelName : ''), SLOTS[slot].mod ? cvRow(p, slot) : null));
  }
  editBox.append(h('div', { class: 'edithead' }, h('h2', {}, PADS[p].name.toUpperCase()), h('span', { class: 'sq-name', style: { color: col } }, `PAD ${String(p + 1).padStart(2, '0')}  //  NOTE ${36 + p} ${noteName(36 + p)}`)),
    h('div', { class: 'sq-name', style: { color: 'var(--accent2)', marginTop: '4px' } }, 'VOICE  ' + (voiceName[p] || '--')),
    h('div', { class: 'engrow' }, es, h('button', { class: 'btn', onclick: (ev) => voiceMenu(p, ev.clientX, ev.clientY), title: 'Load a factory voice or one of yours, or save this pad\'s voice' }, 'VOICE PRESETS'), h('label', { class: 'triglbl' }, 'TRIG', ts), h('div', { class: 'desc' }, info.desc)), grid,
    h('div', { class: 'hint', style: { marginTop: '12px', whiteSpace: 'normal' } }, 'Each control has a CV input: pick a source in its chip, set the depth with the small knob. A dot on the ring shows where the CV takes it. Right-click a pad for its engine.'));
}
function selectPad(p) { selPad = p; bigPads.forEach((b, i) => b.classList.toggle('sel', i === p)); buildEdit(); persist(); }

// ---------- rack view
const strips = [];
function buildStrip(p) {
  const el = strips[p] || h('div', { class: 'strip' });
  dropCtls(el); modDots.splice(0, modDots.length, ...modDots.filter((m) => !el.contains(m.el)));
  const e = padEngine(p), info = ENGINES[e], col = padColor(p);
  el.style.setProperty('--sc', col); el.innerHTML = '';
  const es = h('select', { class: 'sel' }, FAM.map((f, fi) => h('optgroup', { label: f }, ENGINES.map((en, i) => [en, i]).filter(([en]) => en.family === fi).map(([en, i]) => h('option', { value: i }, en.name)))));
  es.value = e; es.addEventListener('change', () => setEngine(p, +es.value));
  const led = h('i'); el.led = led;
  const tr = padTrig(p);
  const btn = h('button', { class: 'padbtn' }, led, `${36 + p}  ${noteName(36 + p)}`, tr ? h('b', { class: 'trigtag', style: { color: SRCCOL[TRIG_SRC[tr]] } }, TRIG_SHORT[tr]) : null);
  btn.addEventListener('pointerdown', (ev) => { ev.preventDefault(); hit(p, 0.85); });
  btn.addEventListener('contextmenu', (ev) => { ev.preventDefault(); showMenu(ev.clientX, ev.clientY, engineItems(p)); });
  const kg = h('div', { class: 'kg2' }, info.compact.map((slot) => { const k = kn(slotIdx(p, slot), { label: info.labels[slot], size: 40, color: col }); addModDot(k, p, slot, 40); return k; }));
  el.append(h('div', { class: 'st', style: { cursor: 'pointer' }, title: 'Voice presets', onclick: (ev) => voiceMenu(p, ev.clientX, ev.clientY) }, PADS[p].name.toUpperCase() + ' ▾'), es, kg, btn);
  strips[p] = el; return el;
}
for (let p = 0; p < 16; p++) buildStrip(p);
const rack = h('div', { class: 'view' }, h('div', { class: 'sect' }, 'PADS 1-8  //  KICK - SNARE - CLAP - TOMS - HATS   (RIGHT-CLICK A KNOB FOR CV)'), h('div', { class: 'strips' }, strips.slice(0, 8)),
  h('div', { class: 'sect' }, 'PADS 9-16  //  HATS - TOMS - CRASH - RIDE'), h('div', { class: 'strips' }, strips.slice(8)));

function rebuildPad(p) {
  bigPads[p].update(); buildStrip(p); if (p === selPad) buildEdit(); recolorSeq(); drawRoutes();
}

// ---------- woggle bug view
const wbScopes = [1, 2, 3, 4, 5].map((s) => { const e = scopeEl(s); allScopes.push(e); return e; });
const ringSvg = (() => { const ns = 'http://www.w3.org/2000/svg', s = document.createElementNS(ns, 'svg'); s.setAttribute('class', 'r'); s.setAttribute('viewBox', '0 0 300 290');
  for (let i = 0; i < 6; i++) { const c = document.createElementNS(ns, 'circle'); c.setAttribute('cx', 150); c.setAttribute('cy', 145); c.setAttribute('r', 62 + 15 * i); c.setAttribute('fill', 'none'); c.setAttribute('stroke', '#9ad0c2'); c.setAttribute('stroke-opacity', 0.32 - 0.04 * i); s.append(c); }
  return s; })();
const clkLed = h('b');
const rateK = kn(IDX.wb_rate, { label: 'CLOCK RATE', size: 96, color: '#9ad0c2' });
const wbDiv = sel(IDX.wb_div), wbSync = sel(IDX.wb_sync);
const wbPanel = h('div', { class: 'panel wb' }, h('div', { style: { display: 'flex', gap: '14px', alignItems: 'baseline' } }, h('span', { class: 'logo', style: { fontSize: '20px' } }, 'WOGGLE BUG'), h('span', { class: 'hint' }, 'RANDOM VOLTAGE GENERATOR // CONTROL OUTPUTS ONLY')),
  h('div', { class: 'wbbody', style: { marginTop: '10px' } },
    h('div', { class: 'wbctl' }, h('div', { class: 'rings' }, ringSvg, rateK, h('div', { class: 'clk' }, clkLed, 'CLOCK')),
      h('div', { class: 'row' }, kn(IDX.wb_smooth, { size: 60, color: SRCCOL[2], label: 'SMOOTH' }), kn(IDX.wb_woggle, { size: 60, color: SRCCOL[3], label: 'WOGGLE' }), kn(IDX.wb_burst, { size: 60, color: SRCCOL[4], label: 'BURST' })),
      h('div', { class: 'row' }, h('div', {}, h('div', { class: 'lbl' }, 'SYNC'), wbSync), h('div', {}, h('div', { class: 'lbl' }, 'DIVISION'), wbDiv))),
    h('div', { class: 'outs' }, wbScopes)));
const lfoPanels = [1, 2].map((l) => {
  const p = 'lfo' + l + '_', col = SRCCOL[5 + l], sc = scopeEl(5 + l, false); allScopes.push(sc);
  const line = (n, c) => h('div', { class: 'line' }, h('span', { class: 'lbl' }, n), c);
  const panel = h('div', { class: 'panel', style: { '--sc': col } }, h('div', { class: 'pt' }, 'LFO ' + l),
    h('div', { class: 'lfo', style: { marginTop: '8px' } }, h('div', { class: 'lfoctl' }, line('SHAPE', sel(IDX[p + 'shape'])), line('SYNC', sel(IDX[p + 'sync'])), line('DIVISION', sel(IDX[p + 'div'])),
      h('div', { class: 'row' }, kn(IDX[p + 'rate'], { size: 60, color: col, label: 'RATE' }), kn(IDX[p + 'phase'], { size: 60, color: col, label: 'PHASE' }))), sc));
  return panel;
});
const routesEl = h('div', { class: 'routes' });
const woggleView = h('div', { class: 'view' }, h('div', { class: 'wbgrid' }, wbPanel, h('div', { class: 'lfos' }, lfoPanels)),
  h('div', { class: 'panel', style: { marginTop: '14px', '--sc': 'var(--accent2)' } }, h('div', { class: 'pt' }, 'CV ROUTINGS IN THIS KIT  //  ASSIGN FROM ANY KNOB: THE CV CHIP IN PAD VIEW, OR RIGHT-CLICK'), routesEl));
function drawRoutes() {
  routesEl.innerHTML = ''; let n = 0;
  for (let p = 0; p < 16; p++) { const t = padTrig(p); if (t) { routesEl.append(h('div', { style: { color: SRCCOL[TRIG_SRC[t]] } }, `${PADS[p].name.toUpperCase()} TRIG  <- ${TRIG_SHORT[t]}`)); n++; } }
  for (let p = 0; p < 16; p++) { const e = ENGINES[padEngine(p)];
    for (const slot of e.full) { if (!SLOTS[slot].mod) continue; const src = Math.round(vals[cvSrcIdx(p, slot)]); if (src <= 0) continue; const d = Math.round(vals[cvDepIdx(p, slot)] * 100);
      routesEl.append(h('div', { style: { color: SRCCOL[src] } }, `${PADS[p].name.toUpperCase()} ${e.labels[slot]}  <- ${META.sourcesShort[src]} ${d > 0 ? '+' : ''}${d}%`)); n++; } }
  if (!n) routesEl.append(h('div', { style: { color: 'var(--label)' } }, 'NOTHING ROUTED YET'));
}
function refreshCv() { drawRoutes(); }
function dimSync() {
  const free = Math.round(vals[IDX.wb_sync]) === 0; rateK.style.opacity = free ? 1 : 0.4; wbDiv.style.opacity = free ? 0.4 : 1;
}

// ---------- sequencer
const demos = [
  { name: 'SUNRISE GROOVE', shuffle: 14, tracks: [[0, 16, 'x.....x...x.....'], [2, 16, '....x.......x...'], [6, 16, 'x.x.x.x.x.x.x.x.'], [10, 16, '..o...o...o...o.'], [3, 16, '............x...'], [1, 16, '...x......x.....']] },
  { name: 'POLY WOGGLE', shuffle: 8, tracks: [[0, 16, 'x...x...x...x...'], [6, 7, 'x.xx.x.'], [8, 11, 'x..o.x..o..'], [15, 5, 'x..o.'], [2, 16, '....x.......x...'], [14, 13, 'x....x...x...'], [9, 12, '...x.....x..']] },
  { name: 'BROKEN DAWN', shuffle: 0, tracks: [[0, 16, 'x.....x...x.....'], [4, 16, '....x.......x..o'], [6, 16, 'x.x.x.x.x.x.x.x.'], [12, 16, '...............x'], [11, 16, '.............x..'], [9, 16, '..............x.'], [13, 32, 'X...............................']] },
  { name: 'TOM RITUAL', shuffle: 20, tracks: [[0, 16, 'x.......x.......'], [5, 16, '..x.....x.x.....'], [7, 16, '....x......x....'], [9, 16, '......x.....x...'], [11, 16, 'x..........x..x.'], [12, 16, '...x.........x..'], [14, 16, '.x......x.....x.'], [6, 16, 'x.x.x.x.x.x.x.x.']] },
];
const seq = DrumSeq({ eng, steps: 32, key: 'woggledrum-seq-v1', demos, tempo: 124, hasShift: true, tracks: PADS.map((p, i) => ({ name: p.name, color: padColor(i) })), audition: (t, v) => hit(t, v || 0.85) });
function recolorSeq() {   // the lines take their pad's module colour
  const tr = seq.el.querySelectorAll('.sq-track'); tr.forEach((b, t) => b.style.setProperty('--tc', padColor(t)));
  const cells = seq.el.querySelectorAll('.sq-cell'), per = cells.length / 16; cells.forEach((c, i) => c.style.setProperty('--tc', padColor(Math.floor(i / per))));
}
const seqView = h('div', { class: 'view' }, h('div', { class: 'panel seqwrap' }, seq.el));
const seqObs = new MutationObserver(() => recolorSeq()); seqObs.observe(seq.el.querySelector('.sq-grid'), { childList: true });

// ---------- patches: 16 factory kits + your own (browser storage), .wdpatch import / export (same format as the plugin)
let user = UI.store.get(UKEY, []);
const kitSel = h('select', { class: 'sel' });
function fillKits() {
  kitSel.innerHTML = '';
  kitSel.append(h('optgroup', { label: 'FACTORY' }, META.kits.map((k, i) => h('option', { value: i }, `PATCH ${String(i + 1).padStart(2, '0')} // ${k.name}`))));
  if (user.length) kitSel.append(h('optgroup', { label: 'YOUR PATCHES' }, user.map((u, i) => h('option', { value: 1000 + i }, u.name))));
  kitSel.value = kitIdx;
}
function drawKitName() { const o = kitSel.selectedOptions[0]; if (o) o.textContent = o.textContent.replace(/ \*$/, '') + (kitDirty ? ' *' : ''); }
kitSel.addEventListener('change', () => loadKit(+kitSel.value));
function applyValues(v) { const l = []; SPECS.forEach((s, i) => { const x = s.id in v ? v[s.id] : s.def; vals[i] = x; l.push(['set_param', [i, x]]); }); eng.batch(l); }
function loadKit(i) {
  kitIdx = i; voiceName = Array(16).fill(''); applyValues(i >= 1000 ? user[i - 1000].v : META.kits[i].v); kitDirty = false; fillKits();
  for (const k in ctls) ctls[k].forEach((c) => c.set(vals[k]));
  for (let p = 0; p < 16; p++) { bigPads[p].update(); buildStrip(p); }
  buildEdit(); recolorSeq(); drawRoutes(); dimSync(); persist();
  UI.setHint((i >= 1000 ? user[i - 1000].name : META.kits[i].name) + (i < 1000 && META.kits[i].desc ? '  —  ' + META.kits[i].desc : ''));
}
const stepKit = (d) => { const all = [...META.kits.map((_, i) => i), ...user.map((_, i) => 1000 + i)]; const j = all.indexOf(kitIdx); loadKit(all[(j + d + all.length) % all.length]); };
function currentValues() { const v = {}; SPECS.forEach((s, i) => { if (vals[i] !== s.def) v[s.id] = vals[i]; }); return v; }
function saveAs() {
  const name = (prompt('Name for this patch:', kitIdx >= 1000 ? user[kitIdx - 1000].name : 'MY PATCH') || '').trim().toUpperCase().slice(0, 40);
  if (!name) return;
  const j = user.findIndex((u) => u.name === name); const entry = { name, v: currentValues() };
  if (j >= 0) user[j] = entry; else user.push(entry);
  UI.store.set(UKEY, user); kitIdx = 1000 + (j >= 0 ? j : user.length - 1); kitDirty = false; fillKits(); persist(); UI.setHint('SAVED: ' + name);
}
function exportPatch() {
  const name = kitIdx >= 1000 ? user[kitIdx - 1000].name : META.kits[kitIdx].name;
  const esc = (s) => s.replace(/&/g, '&amp;').replace(/"/g, '&quot;').replace(/</g, '&lt;');
  const xml = `<?xml version="1.0" encoding="UTF-8"?>\n\n<WoggleDrumPatch name="${esc(name)}" version="1">\n` + SPECS.map((s, i) => `  <Param id="${s.id}" value="${vals[i]}"/>`).join('\n') + '\n</WoggleDrumPatch>\n';
  const a = h('a', { href: URL.createObjectURL(new Blob([xml], { type: 'application/xml' })), download: name.replace(/[^A-Za-z0-9 _-]/g, '') + '.wdpatch' }); document.body.append(a); a.click(); a.remove();
}
function importPatch() {
  const inp = h('input', { type: 'file', accept: '.wdpatch,.xml' });
  inp.addEventListener('change', async () => {
    const f = inp.files[0]; if (!f) return; const doc = new DOMParser().parseFromString(await f.text(), 'application/xml');
    const root = doc.documentElement; if (root.nodeName !== 'WoggleDrumPatch') { UI.setHint('NOT A WOGGLE DRUM PATCH'); return; }
    const v = {}; root.querySelectorAll('Param').forEach((p) => v[p.getAttribute('id')] = parseFloat(p.getAttribute('value')));
    const name = (root.getAttribute('name') || f.name.replace(/\.\w+$/, '')).toUpperCase();
    const j = user.findIndex((u) => u.name === name); if (j >= 0) user[j] = { name, v }; else user.push({ name, v });
    UI.store.set(UKEY, user); loadKit(1000 + (j >= 0 ? j : user.length - 1));
  });
  inp.click();
}

// ---------- header
const meterL = h('i'), meterR = h('i');
const outK = kn(IDX.master_level, { label: 'OUT', size: 38, color: '#ffd3a8' });
const layoutSel = select(['PADS 36-51', 'KEYS FROM C2', 'KEYS FROM C3', 'GENERAL MIDI'], UI.store.get('woggledrum-layout', 3), (v) => { eng.call('set_layout', v); UI.store.set('woggledrum-layout', v); });
layoutSel.title = 'Which MIDI notes play the pads';
const VIEWS = [['RACK VIEW', rack], ['PAD VIEW', padsView], ['SEQ VIEW', seqView], ['WOGGLE BUG', woggleView]];
const tabs = VIEWS.map(([n], i) => h('button', { class: 'tab' + (i === 3 ? ' wb' : ''), onclick: () => showView(i) }, n));
function showView(i) { view = i; tabs.forEach((t, j) => t.classList.toggle('on', j === i)); VIEWS.forEach(([, v], j) => v.classList.toggle('on', j === i)); persist(); }
const playTop = h('button', { class: 'btn', onclick: () => { seq.setPlay(!seq.isPlaying()); } }, '▶ / ■');
const hint = h('div', { class: 'hint' }); const midiSt = h('span', { class: 'hint' }, 'MIDI');
const sun = h('div');
sun.innerHTML = '<svg width="44" height="34" viewBox="0 0 44 34"><defs><linearGradient id="sg" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ffd59a"/><stop offset="1" stop-color="#ef8a62"/></linearGradient></defs>' +
  Array.from({ length: 7 }, (_, i) => { const a = Math.PI * (1 + (i + 0.5) / 7); return `<line x1="${22 + Math.cos(a) * 15}" y1="${26 + Math.sin(a) * 15}" x2="${22 + Math.cos(a) * 21}" y2="${26 + Math.sin(a) * 21}" stroke="#ffc98a" stroke-width="1.6"/>`; }).join('') +
  '<path d="M9 26 A13 13 0 0 1 35 26 Z" fill="url(#sg)"/><rect x="0" y="26" width="44" height="1.6" fill="#ffd3a8"/></svg>';
document.getElementById('app').append(
  h('div', { class: 'top' }, h('div', { class: 'brand' }, sun, h('div', {}, h('div', { class: 'logo' }, 'WOGGLE DRUM'), h('div', { class: 'sub' }, 'BRAIDS // PLAITS // PEAKS  +  WOGGLE BUG'))),
    h('div', { class: 'tabs' }, tabs), h('div', { style: { flex: 1 } }),
    h('div', { class: 'kit' }, h('button', { class: 'arrow', onclick: () => stepKit(-1) }, '◀'), kitSel, h('button', { class: 'arrow', onclick: () => stepKit(1) }, '▶')),
    h('button', { class: 'btn', onclick: saveAs, title: 'Save the current sound as your own patch (kept in this browser)' }, 'SAVE AS'),
    h('button', { class: 'btn', onclick: exportPatch, title: 'Download as a .wdpatch file - the plugin opens it too' }, 'EXPORT'),
    h('button', { class: 'btn', onclick: importPatch, title: 'Load a .wdpatch file (from the plugin or this page)' }, 'IMPORT'),
    layoutSel, playTop, h('button', { class: 'btn', onclick: () => { eng.call('panic'); seq.setPlay(false); } }, 'PANIC'),
    h('div', { class: 'out' }, outK, h('div', { class: 'vm' }, h('div', {}, meterL), h('div', {}, meterR)))),
  rack, padsView, seqView, woggleView,
  h('div', { class: 'foot' }, hint, h('span', { class: 'hint' }, 'Keys A W S E D F T G Y H U J K O L P play pads 1-16 · Space play/stop · Right-click a pad: engine + voices · right-click a knob: CV'), midiSt),
  Object.assign(document.createElementNS('http://www.w3.org/2000/svg', 'svg'), { innerHTML: '<defs><radialGradient id="kgrad" cx="45%" cy="35%" r="70%"><stop offset="0" stop-color="#4a3b5e"/><stop offset="0.7" stop-color="#2a2140"/><stop offset="1" stop-color="#3d2838"/></radialGradient></defs>' }));
document.querySelector('#app > svg:last-child').setAttribute('style', 'position:absolute;width:0;height:0');
UI.bindHint(hint, 'Woggle Drum by LexLongcoding — browser edition. The original Mutable Instruments Braids, Plaits and Peaks code, compiled to WebAssembly. Hover any control for help.');
fillKits(); drawKitName(); showView(view); selectPad(selPad); drawRoutes(); dimSync(); recolorSeq();
for (const i of [IDX.wb_sync, IDX.lfo1_sync, IDX.lfo2_sync]) (ctls[i] = ctls[i] || []).push({ set: () => dimSync(), get: () => null });
wbSync.addEventListener('change', dimSync);
UI.keys((n, v) => { if (v > 0) hit(clamp(n - 36, 0, 15), v); }, { base: 36 });
window.addEventListener('keydown', (e) => { if (e.code === 'Space' && !/INPUT|SELECT/.test(e.target.tagName)) { e.preventDefault(); playTop.click(); } });

// sunrise rays behind everything (drawn once per resize)
const rays = h('canvas', { id: 'rays' }); document.body.prepend(rays);
function drawRays() {
  const W = rays.width = innerWidth, H = rays.height = innerHeight, g = rays.getContext('2d'), cx = W / 2, cy = H * 1.08;
  let seed = 11; const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
  for (let i = 0; i < 26; i++) { const a = Math.PI * (1.06 + 0.88 * (i + 0.5) / 26), w = 0.01 + 0.018 * rnd(), len = H * (1.2 + 0.5 * rnd());
    const gr = g.createLinearGradient(cx, cy, cx + Math.cos(a) * len, cy + Math.sin(a) * len); gr.addColorStop(0, `rgba(255,201,138,${0.04 + 0.03 * rnd()})`); gr.addColorStop(1, 'rgba(255,201,138,0)');
    g.fillStyle = gr; g.beginPath(); g.moveTo(cx, cy); g.lineTo(cx + Math.cos(a - w) * len, cy + Math.sin(a - w) * len); g.lineTo(cx + Math.cos(a + w) * len, cy + Math.sin(a + w) * len); g.fill(); }
  for (let i = 0; i < 70; i++) { const x = rnd() * W, y = Math.pow(rnd(), 1.8) * H * 0.45, al = (0.05 + 0.25 * rnd()) * (1 - y / (H * 0.45)); g.fillStyle = `rgba(255,244,230,${al})`; g.fillRect(x, y, 1 + rnd(), 1 + rnd()); }
}
drawRays(); addEventListener('resize', drawRays);

// ---------- playing
function hit(pad, vel = 0.85) { eng.call('hit', pad, vel); }

// ---------- status from the engine (~40 Hz)
const lastHits = Array(16).fill(0); const flash = Array(16).fill(0); let scopeTick = 0;
eng.onStatus = (s) => {
  seq.status(Array.from(s.slice(0, 16)), s[32], s[33]); playTop.classList.toggle('on', s[34] > 0);
  for (let p = 0; p < 16; p++) {
    if (s[44 + p] !== lastHits[p]) { lastHits[p] = s[44 + p]; flash[p] = 1; }
    const lit = flash[p] > 0.15 || s[16 + p] > 0.05; bigPads[p].classList.toggle('hit', flash[p] > 0.15);
    if (strips[p].led) strips[p].led.style.opacity = 0.3 + 0.7 * Math.min(1, flash[p] + s[16 + p] * 1.5);
    flash[p] *= 0.7; void lit;
  }
  const m = (v) => clamp((20 * Math.log10(v + 1e-6) + 48) / 48 * 100, 0, 100) + '%';
  meterL.style.height = m(s[35]); meterR.style.height = m(s[36]);
  for (let k = 1; k < 8; k++) { const hh = scopeHist[k]; hh.copyWithin(0, 1); hh[hh.length - 1] = s[36 + k]; }
  clkLed.style.opacity = 0.2 + 0.8 * s[41];
  ringSvg.style.opacity = 0.65 + 0.35 * s[41];
  // modulation dots on the knobs
  for (const d of modDots) {
    const n = s[64 + d.pad * NSLOT + d.slot];
    if (!(n >= 0)) { d.dot.style.display = d.arc.style.display = 'none'; continue; }
    const src = Math.round(vals[cvSrcIdx(d.pad, d.slot)]), col = SRCCOL[src] || '#fff';
    const S = d.size, C = S / 2, R = S / 2 - 4 + 3.5, deg = -135 + 270 * n, t = (deg - 90) * Math.PI / 180;
    const base = UI.range(SPECS[slotIdx(d.pad, d.slot)].min, SPECS[slotIdx(d.pad, d.slot)].max, SPECS[slotIdx(d.pad, d.slot)].centre).toNorm(vals[slotIdx(d.pad, d.slot)]);
    const d0 = -135 + 270 * base, a0 = Math.min(d0, deg), a1 = Math.max(d0, deg);
    const pt = (dg) => { const tt = (dg - 90) * Math.PI / 180; return [C + R * Math.cos(tt), C + R * Math.sin(tt)]; };
    const [x0, y0] = pt(a0), [x1, y1] = pt(a1);
    d.dot.setAttribute('cx', C + R * Math.cos(t)); d.dot.setAttribute('cy', C + R * Math.sin(t)); d.dot.setAttribute('fill', col);
    d.arc.setAttribute('d', a1 - a0 < 0.5 ? '' : `M${x0} ${y0} A${R} ${R} 0 ${a1 - a0 > 180 ? 1 : 0} 1 ${x1} ${y1}`); d.arc.setAttribute('stroke', col);
    d.dot.style.display = d.arc.style.display = '';
  }
  if (++scopeTick % 2 === 0) for (const sc of allScopes) if (sc.offsetParent) sc.draw();
};
UI.midi((d) => {
  const t = d[0] & 0xf0;
  if (t === 0x90 && d[2] > 0) eng.call('note_on', d[1], d[2] / 127);
  else if (t === 0xb0 && (d[1] === 120 || d[1] === 123)) eng.call('panic');
  else if (d[0] === 0xfa) seq.setPlay(true); else if (d[0] === 0xfc) seq.setPlay(false);
}, midiSt);
UI.startOverlay('WOGGLE DRUM', 'Braids, Plaits and Peaks — the original Mutable Instruments code — on 16 pads, with a Woggle Bug and two LFOs to modulate every control. Running in your browser.', async () => {
  await eng.start({ boot: [...vals.map((v, i) => ['set_param', [i, v]]), ['set_layout', [UI.store.get('woggledrum-layout', 3)]], ...seq.bootCalls()] });
});
