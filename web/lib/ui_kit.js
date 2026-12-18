// Shared browser UI kit for the LexLongcoding instrument ports.
const UI = (() => {
  const h = (tag, attrs = {}, ...kids) => {
    const el = document.createElement(tag);
    for (const [k, v] of Object.entries(attrs || {})) {
      if (k === 'class') el.className = v; else if (k === 'style' && typeof v === 'object') { for (const [sk, sv] of Object.entries(v)) sk.startsWith('--') ? el.style.setProperty(sk, sv) : (el.style[sk] = sv); }
      else if (k.startsWith('on')) el.addEventListener(k.slice(2), v); else if (v !== undefined && v !== null && v !== false) el.setAttribute(k, v === true ? '' : v);
    }
    for (const c of kids.flat()) if (c !== null && c !== undefined && c !== false) el.append(c.nodeType ? c : document.createTextNode(c));
    return el;
  };
  const clamp = (v, a, b) => Math.min(b, Math.max(a, v));

  // ---- value mapping (JUCE NormalisableRange with skew-for-centre)
  function range(min, max, centre, step) {
    const skew = centre > min && centre < max ? Math.log(0.5) / Math.log((centre - min) / (max - min)) : 1;
    return {
      min, max, step: step || 0,
      toNorm(v) { const p = clamp((v - min) / (max - min), 0, 1); return skew === 1 ? p : Math.pow(p, skew); },
      fromNorm(n) { n = clamp(n, 0, 1); let v = min + (max - min) * (skew === 1 ? n : Math.exp(Math.log(n || 1e-12) / skew)); if (step) v = Math.round(v / step) * step; return clamp(v, min, max); }
    };
  }

  // ---- hint bar
  let hintEl = null; const setHint = (t) => { if (hintEl) hintEl.textContent = t || hintEl.dataset.idle || ''; };

  // ---- knob
  function knob({ label, min = 0, max = 1, centre = 0, step = 0, value, def, size = 46, color, fmt, onChange, hint, bipolar, cls }) {
    const r = range(min, max, centre, step);
    let v = value ?? def ?? min; const defV = def ?? v;
    const S = size, R = S / 2 - 4, C = S / 2;
    const a0 = -135, a1 = 135;
    const pt = (deg, rad) => { const t = (deg - 90) * Math.PI / 180; return [C + rad * Math.cos(t), C + rad * Math.sin(t)]; };
    const arc = (d0, d1, rad) => { const [x0, y0] = pt(d0, rad), [x1, y1] = pt(d1, rad); return `M${x0} ${y0} A${rad} ${rad} 0 ${Math.abs(d1 - d0) > 180 ? 1 : 0} ${d1 > d0 ? 1 : 0} ${x1} ${y1}`; };
    const ns = 'http://www.w3.org/2000/svg';
    const svg = document.createElementNS(ns, 'svg'); svg.setAttribute('width', S); svg.setAttribute('height', S); svg.setAttribute('viewBox', `0 0 ${S} ${S}`);
    const track = document.createElementNS(ns, 'path'); track.setAttribute('class', 'k-track'); track.setAttribute('d', arc(a0, a1, R));
    const val = document.createElementNS(ns, 'path'); val.setAttribute('class', 'k-val');
    const body = document.createElementNS(ns, 'circle'); body.setAttribute('class', 'k-body'); body.setAttribute('cx', C); body.setAttribute('cy', C); body.setAttribute('r', R - 4);
    const ptr = document.createElementNS(ns, 'line'); ptr.setAttribute('class', 'k-ptr');
    svg.append(track, val, body, ptr);
    const readout = h('div', { class: 'k-read' });
    const el = h('div', { class: 'knob ' + (cls || ''), style: color ? { '--kc': color } : {} }, svg, h('div', { class: 'k-label' }, label || ''), readout);
    const show = () => fmt ? fmt(v) : (Math.abs(v) >= 100 ? Math.round(v) : +v.toFixed(2));
    function draw() {
      const n = r.toNorm(v), d = a0 + (a1 - a0) * n;
      const from = bipolar ? 0 : a0;
      val.setAttribute('d', Math.abs(d - from) < 0.5 ? '' : arc(Math.min(from, d), Math.max(from, d), R));
      const [x0, y0] = pt(d, R * 0.25), [x1, y1] = pt(d, R - 6);
      ptr.setAttribute('x1', x0); ptr.setAttribute('y1', y0); ptr.setAttribute('x2', x1); ptr.setAttribute('y2', y1);
      readout.textContent = show();
    }
    function set(nv, emit = true) { nv = clamp(nv, min, max); if (step) nv = Math.round(nv / step) * step; if (nv === v) return; v = nv; draw(); if (emit && onChange) onChange(v); }
    let drag = null;
    svg.addEventListener('pointerdown', (e) => { e.preventDefault(); svg.setPointerCapture(e.pointerId); drag = { y: e.clientY, n: r.toNorm(v) }; el.classList.add('active'); setHint((hint || label) + ': ' + show()); });
    svg.addEventListener('pointermove', (e) => { if (!drag) return; const sens = e.shiftKey ? 0.0012 : 0.006; drag.n = clamp(drag.n + (drag.y - e.clientY) * sens, 0, 1); drag.y = e.clientY; set(r.fromNorm(drag.n)); setHint((hint || label) + ': ' + show()); });
    const end = () => { drag = null; el.classList.remove('active'); };
    svg.addEventListener('pointerup', end); svg.addEventListener('pointercancel', end);
    svg.addEventListener('dblclick', () => set(defV));
    svg.addEventListener('wheel', (e) => { e.preventDefault(); const d = (e.deltaY < 0 ? 1 : -1) * (e.shiftKey ? 0.002 : 0.02); set(step && (max - min) / step < 60 ? v + Math.sign(d) * step : r.fromNorm(r.toNorm(v) + d)); setHint((hint || label) + ': ' + show()); }, { passive: false });
    el.addEventListener('mouseenter', () => setHint((hint || label) + ': ' + show() + '   (drag, wheel, double-click resets, shift = fine)'));
    el.addEventListener('mouseleave', () => setHint());
    draw();
    el.set = (nv) => set(nv, false); el.get = () => v;
    return el;
  }

  function select(options, value, onChange, cls) {
    const s = h('select', { class: 'sel ' + (cls || '') }, options.map((o, i) => h('option', { value: i }, o)));
    s.value = value; s.addEventListener('change', () => onChange && onChange(+s.value));
    s.set = (v) => { s.value = v; }; return s;
  }
  function toggle(label, value, onChange, cls) {
    const b = h('button', { class: 'tog ' + (cls || '') }, label); let v = !!value;
    const draw = () => b.classList.toggle('on', v);
    b.addEventListener('click', () => { v = !v; draw(); onChange && onChange(v); });
    b.set = (nv) => { v = !!nv; draw(); }; b.get = () => v; draw(); return b;
  }
  function radio(labels, value, onChange, cls) {
    let v = value; const wrap = h('div', { class: 'radio ' + (cls || '') });
    const btns = labels.map((l, i) => h('button', { class: 'tog', onclick: () => { v = i; draw(); onChange && onChange(i); } }, l));
    const draw = () => btns.forEach((b, i) => b.classList.toggle('on', i === v));
    wrap.append(...btns); wrap.set = (nv) => { v = nv; draw(); }; draw(); return wrap;
  }

  // ---- piano keyboard (mouse / touch); computer keys handled by keys()
  function keyboard({ lo = 36, hi = 72, onNote, height = 90 }) {
    const el = h('div', { class: 'kbd', style: { height: height + 'px' } });
    const black = (n) => [1, 3, 6, 8, 10].includes(n % 12);
    const whites = []; for (let n = lo; n <= hi; n++) if (!black(n)) whites.push(n);
    const W = 100 / whites.length; const keys = {};
    whites.forEach((n, i) => { const k = h('div', { class: 'wk', style: { left: i * W + '%', width: W + '%' } }, n % 12 === 0 ? h('span', {}, 'C' + (Math.floor(n / 12) - 2)) : null); k.dataset.n = n; keys[n] = k; el.append(k); });
    for (let n = lo; n <= hi; n++) if (black(n)) { const i = whites.indexOf(n - 1); const k = h('div', { class: 'bk', style: { left: (i + 1) * W - W * 0.32 + '%', width: W * 0.64 + '%' } }); k.dataset.n = n; keys[n] = k; el.append(k); }
    const held = new Map();
    const noteAt = (e) => { const t = document.elementFromPoint(e.clientX, e.clientY); return t && t.dataset && t.dataset.n ? +t.dataset.n : (t && t.parentNode && t.parentNode.dataset && t.parentNode.dataset.n ? +t.parentNode.dataset.n : null); };
    const velAt = (e, n) => { const k = keys[n]; if (!k) return 0.8; const r = k.getBoundingClientRect(); return clamp(0.35 + 0.65 * (e.clientY - r.top) / r.height, 0.2, 1); };
    el.addEventListener('pointerdown', (e) => { e.preventDefault(); el.setPointerCapture(e.pointerId); const n = noteAt(e); if (n === null) return; held.set(e.pointerId, n); onNote(n, velAt(e, n)); });
    el.addEventListener('pointermove', (e) => { if (!held.has(e.pointerId)) return; const n = noteAt(e); const o = held.get(e.pointerId); if (n !== null && n !== o) { onNote(o, 0); held.set(e.pointerId, n); onNote(n, velAt(e, n)); } });
    const up = (e) => { if (!held.has(e.pointerId)) return; onNote(held.get(e.pointerId), 0); held.delete(e.pointerId); };
    el.addEventListener('pointerup', up); el.addEventListener('pointercancel', up);
    el.light = (n, on) => { if (keys[n]) keys[n].classList.toggle('down', on); };
    return el;
  }
  // Computer keyboard: A W S E D F T G Y H U J K O L P ; play notes, Z/X octave.
  function keys(onNote, { base = 48, onOctave } = {}) {
    const map = 'awsedftgyhujkolp;'; let oct = 0; const down = new Map();
    window.addEventListener('keydown', (e) => {
      if (e.repeat || e.ctrlKey || e.metaKey || e.altKey || /INPUT|SELECT|TEXTAREA/.test(e.target.tagName)) return;
      const k = e.key.toLowerCase();
      if (k === 'z' || k === 'x') { oct = clamp(oct + (k === 'z' ? -1 : 1), -3, 3); onOctave && onOctave(base + oct * 12); return; }
      const i = map.indexOf(k); if (i < 0 || down.has(k)) return;
      const n = base + oct * 12 + i; down.set(k, n); onNote(n, e.shiftKey ? 1 : 0.75);
    });
    window.addEventListener('keyup', (e) => { const k = e.key.toLowerCase(); if (down.has(k)) { onNote(down.get(k), 0); down.delete(k); } });
    window.addEventListener('blur', () => { for (const n of down.values()) onNote(n, 0); down.clear(); });
  }

  // ---- Web MIDI
  function midi(onMsg, statusEl) {
    if (!navigator.requestMIDIAccess) { if (statusEl) statusEl.textContent = 'MIDI: n/a'; return; }
    navigator.requestMIDIAccess().then((acc) => {
      const hook = () => { let n = 0; acc.inputs.forEach((inp) => { inp.onmidimessage = (m) => { onMsg(m.data); if (statusEl) { statusEl.classList.add('blink'); setTimeout(() => statusEl.classList.remove('blink'), 80); } }; n++; }); if (statusEl) statusEl.textContent = n ? `MIDI: ${n} in` : 'MIDI: none'; };
      hook(); acc.onstatechange = hook;
    }).catch(() => { if (statusEl) statusEl.textContent = 'MIDI: blocked'; });
  }

  // ---- engine host
  class Engine {
    constructor(wasmB64, workletSrc) { this.wasmB64 = wasmB64; this.workletSrc = workletSrc; this.queue = []; this.onStatus = null; this.ready = false; this.qid = 0; this.pending = {}; }
    async start({ boot = [], input = false } = {}) {
      const ctx = this.ctx = new (window.AudioContext || window.webkitAudioContext)({ latencyHint: 'interactive' });
      const bin = Uint8Array.from(atob(this.wasmB64), (c) => c.charCodeAt(0));
      this.analyser = ctx.createAnalyser(); this.analyser.fftSize = 2048;
      let worklet = false;
      for (const url of [URL.createObjectURL(new Blob([this.workletSrc], { type: 'application/javascript' })), 'data:application/javascript;base64,' + btoa(unescape(encodeURIComponent(this.workletSrc)))]) {
        try { await ctx.audioWorklet.addModule(url); worklet = true; break; } catch (e) { console.warn('worklet load failed, trying next', e.message); }
      }
      if (worklet) {
        const node = this.node = new AudioWorkletNode(ctx, 'wasm-instrument', { numberOfInputs: 1, numberOfOutputs: 1, outputChannelCount: [2], processorOptions: { wasm: bin.buffer, boot } });
        await new Promise((res) => { node.port.onmessage = (ev) => this.onMsg(ev.data, res); });
      } else this.startFallback(bin, boot);
      this.node.connect(this.analyser); this.node.connect(ctx.destination);
      for (const q of this.queue) this.post(q); this.queue = [];
      if (ctx.state !== 'running') await ctx.resume();
      return this;
    }
    onMsg(m, res) { if (m.t === 'ready') { this.ready = true; res && res(); } else if (m.t === 'st') this.onStatus && this.onStatus(m.v); else if (m.t === 'r') { this.pending[m.id] && this.pending[m.id](m.v); delete this.pending[m.id]; } else if (m.t === 'err') console.error(m.msg); }
    // Main-thread fallback (ScriptProcessor) for pages where AudioWorklet modules can't load.
    startFallback(bin, boot) {
      const mod = new WebAssembly.Module(bin), imports = {};
      for (const im of WebAssembly.Module.imports(mod)) if (im.kind === 'function') (imports[im.module] = imports[im.module] || {})[im.name] = () => 0;
      const e = new WebAssembly.Instance(mod, imports).exports; if (e._initialize) e._initialize();
      e.init(this.ctx.sampleRate); for (const [f, a] of boot) if (e[f]) e[f](...a);
      const sp = this.node = this.ctx.createScriptProcessor(1024, 1, 2); let cnt = 0;
      sp.onaudioprocess = (ev) => {
        const L = ev.outputBuffer.getChannelData(0), R = ev.outputBuffer.getChannelData(1), I = ev.inputBuffer.getChannelData(0);
        for (let o = 0; o < L.length; o += 128) {
          if (e.in_ptr) new Float32Array(e.memory.buffer, e.in_ptr(), 128).set(I.subarray(o, o + 128));
          e.process(128); L.set(new Float32Array(e.memory.buffer, e.out_l(), 128), o); R.set(new Float32Array(e.memory.buffer, e.out_r(), 128), o);
        }
        if (e.status && (cnt += L.length) >= this.ctx.sampleRate / 40) { cnt = 0; this.onStatus && this.onStatus(new Float32Array(e.memory.buffer, e.status(), e.status_len()).slice()); }
      };
      this.fallback = e; this.ready = true;
    }
    post(m) {
      if (!this.ready) { this.queue.push(m); return; }
      if (!this.fallback) { this.node.port.postMessage(m); return; }
      const e = this.fallback;
      if (m.t === 'c') { const r = e[m.f](...(m.a || [])); if (m.id !== undefined) setTimeout(() => this.onMsg({ t: 'r', id: m.id, v: r })); }
      else if (m.t === 'b') for (const [f, a] of m.l) e[f](...(a || []));
      else if (m.t === 'w') new Float32Array(e.memory.buffer, e[m.f](...(m.a || [])) + m.off * 4, m.d.length).set(m.d);
      else if (m.t === 'rd') { const p = e[m.f](...(m.a || [])); const v = (m.u8 ? new Uint8Array(e.memory.buffer, p, m.n) : new Float32Array(e.memory.buffer, p, m.n)).slice(); setTimeout(() => this.onMsg({ t: 'r', id: m.id, v })); }
    }
    read(f, a, n, u8) { return new Promise((res) => { const id = ++this.qid; this.pending[id] = res; this.post({ t: 'rd', f, a, n, u8, id }); }); }
    write(ptrFn, args, off, data) { this.post({ t: 'w', f: ptrFn, a: args, off, d: data }); }
    call(f, ...a) { this.post({ t: 'c', f, a }); }
    batch(l) { if (l.length) this.post({ t: 'b', l }); }
    ask(f, ...a) { return new Promise((res) => { const id = ++this.qid; this.pending[id] = res; this.post({ t: 'c', f, a, id }); }); }
    async connectInput() {
      const stream = await navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: false, noiseSuppression: false, autoGainControl: false } });
      this.inputNode = this.ctx.createMediaStreamSource(stream); this.inputNode.connect(this.node); return stream;
    }
  }

  // ---- oscilloscope from an AnalyserNode
  function scope(canvas, getAnalyser, color) {
    const g = canvas.getContext('2d'); const buf = new Float32Array(2048);
    (function draw() {
      requestAnimationFrame(draw);
      const W = canvas.width = canvas.clientWidth * devicePixelRatio, H = canvas.height = canvas.clientHeight * devicePixelRatio;
      g.clearRect(0, 0, W, H); g.strokeStyle = 'rgba(255,255,255,.07)'; g.lineWidth = 1;
      for (let i = 1; i < 4; i++) { g.beginPath(); g.moveTo(0, H * i / 4); g.lineTo(W, H * i / 4); g.stroke(); }
      const an = getAnalyser(); if (!an) return; an.getFloatTimeDomainData(buf);
      let s = 0; for (let i = 1; i < 1024; i++) if (buf[i - 1] < 0 && buf[i] >= 0) { s = i; break; }
      g.strokeStyle = color || getComputedStyle(canvas).color; g.lineWidth = 2 * devicePixelRatio; g.shadowColor = g.strokeStyle; g.shadowBlur = 8; g.beginPath();
      for (let i = 0; i < 1024; i++) { const x = i / 1023 * W, y = H / 2 - buf[s + i] * H * 0.45; i ? g.lineTo(x, y) : g.moveTo(x, y); }
      g.stroke(); g.shadowBlur = 0;
    })();
  }

  // ---- start overlay (browsers need a click before audio)
  function startOverlay(title, sub, onStart) {
    const ov = h('div', { class: 'overlay' }, h('div', { class: 'ov-box' }, h('div', { class: 'ov-title' }, title), h('div', { class: 'ov-sub' }, sub), h('button', { class: 'ov-btn' }, 'POWER ON')));
    document.body.append(ov);
    const go = async () => { ov.querySelector('button').textContent = 'STARTING…'; try { await onStart(); ov.remove(); } catch (e) { ov.querySelector('.ov-sub').textContent = 'Audio could not start: ' + e.message; console.error(e); } };
    ov.querySelector('button').addEventListener('click', go, { once: true });
  }

  const noteName = (n, octOffset = -2) => ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'][((n % 12) + 12) % 12] + (Math.floor(n / 12) + octOffset);
  const store = { get(k, d) { try { const v = localStorage.getItem(k); return v ? JSON.parse(v) : d; } catch { return d; } }, set(k, v) { try { localStorage.setItem(k, JSON.stringify(v)); } catch {} } };
  function bindHint(el, idle) { hintEl = el; el.dataset.idle = idle; el.textContent = idle; }
  function tip(el, text) { el.addEventListener('mouseenter', () => setHint(text)); el.addEventListener('mouseleave', () => setHint()); return el; }
  return { h, clamp, range, knob, select, toggle, radio, keyboard, keys, midi, Engine, scope, startOverlay, noteName, store, bindHint, setHint, tip };
})();

// Shared step-sequencer panel for the drum machines (dseq / decu Sequencer: 16 slots x 16 tracks x N steps).
// Engine exports used: set_vel, set_prob, set_roll, set_len, set_shuffle, select_slot, set_play, set_rec, set_tempo,
// set_mutes, vel_ptr(slot) (uint8 [16][steps]).
function DrumSeq({ eng, tracks, steps, key, demos = [], audition, tempo = 124, hasShift = false }) {
  const { h, clamp, knob } = UI;
  const NS = 16, NT = tracks.length;
  const blank = () => ({ v: Array(NT * steps).fill(0), p: Array(NT * steps).fill(100), r: Array(NT * steps).fill(0), s: Array(NT * steps).fill(0), len: Array(NT).fill(16), sh: 0, name: '' });
  let st = UI.store.get(key, null);
  if (!st || !st.pats || st.pats.length !== NS || st.pats[0].v.length !== NT * steps || !st.pats[0].s) {
    st = { pats: Array.from({ length: NS }, blank), slot: 0, tempo, mutes: 0, solos: 0 };
    demos.forEach((d, i) => { const p = st.pats[i]; p.name = d.name; p.sh = d.shuffle || 0; for (const [t, len, row] of d.tracks) { p.len[t] = len; [...row].forEach((ch, s) => { if (s < steps) p.v[t * steps + s] = ch === 'X' ? 127 : ch === 'x' ? 100 : ch === 'o' ? 60 : 0; }); } });
  }
  let saveT = 0; const persist = () => { clearTimeout(saveT); saveT = setTimeout(() => UI.store.set(key, st), 400); };
  let playing = false, rec = false, mode = 0, page = 0, cur = Array(NT).fill(-1), clip = null;
  const perPage = Math.min(steps, 32), pages = steps / perPage;
  const P = () => st.pats[st.slot];
  function syncSlot(s, list = []) {
    const p = st.pats[s];
    for (let t = 0; t < NT; t++) { list.push(['set_len', [s, t, p.len[t]]]); for (let k = 0; k < steps; k++) { const i = t * steps + k; list.push(['set_vel', [s, t, k, p.v[i]]], ['set_prob', [s, t, k, p.p[i]]], ['set_roll', [s, t, k, p.r[i]]]); if (hasShift) list.push(['set_shift', [s, t, k, p.s[i]]]); } }
    list.push(['set_shuffle', [s, p.sh]]); return list;
  }
  const bootCalls = () => { const l = []; for (let s = 0; s < NS; s++) syncSlot(s, l); l.push(['select_slot', [st.slot]], ['set_tempo', [st.tempo]], ['set_mutes', [st.mutes, st.solos]]); return l; };

  // ---- toolbar
  const playBtn = h('button', { class: 'sq-btn play', onclick: () => setPlay(!playing) }, '▶ PLAY');
  const recBtn = h('button', { class: 'sq-btn rec', onclick: () => { rec = !rec; recBtn.classList.toggle('on', rec); eng.call('set_rec', rec ? 1 : 0); } }, '● REC');
  function setPlay(on) { playing = on; playBtn.classList.toggle('on', on); playBtn.textContent = on ? '■ STOP' : '▶ PLAY'; eng.call('set_play', on ? 1 : 0); if (!on) { cur.fill(-1); draw(); } }
  const slotBtns = Array.from({ length: NS }, (_, i) => h('button', { class: 'sq-slot', onclick: () => { st.slot = i; eng.call('select_slot', i); persist(); drawAll(); } }, String(i + 1)));
  const tempoK = knob({ label: 'TEMPO', min: 40, max: 300, value: st.tempo, def: 124, step: 0.5, size: 38, fmt: (v) => v.toFixed(1) + ' BPM', onChange: (v) => { st.tempo = v; eng.call('set_tempo', v); persist(); } });
  const shufK = knob({ label: 'SWING', min: 0, max: 127, step: 1, value: P().sh, def: 0, size: 38, fmt: (v) => Math.round(v / 127 * 100) + '%', onChange: (v) => { P().sh = v; eng.call('set_shuffle', st.slot, v); persist(); } });
  const modeBtns = ['VELOCITY', 'CHANCE', 'ROLL', ...(hasShift ? ['SHIFT'] : [])].map((m, i) => h('button', { class: 'sq-btn sm', onclick: () => { mode = i; modeBtns.forEach((b, j) => b.classList.toggle('on', j === i)); draw(); } }, m)); modeBtns[0].classList.add('on');
  const pageBtns = pages > 1 ? Array.from({ length: pages }, (_, i) => h('button', { class: 'sq-btn sm', onclick: () => { page = i; pageBtns.forEach((b, j) => b.classList.toggle('on', j === i)); build(); draw(); } }, `BARS ${i * 2 + 1}-${i * 2 + 2}`)) : [];
  if (pageBtns[0]) pageBtns[0].classList.add('on');
  const nameEl = h('span', { class: 'sq-name' });
  function edit(fn) {
    const p = P(), before = JSON.parse(JSON.stringify(p)); fn(p); const s = st.slot, l = [];
    for (let i = 0; i < NT * steps; i++) { const t = Math.floor(i / steps), k = i % steps;
      if (p.v[i] !== before.v[i]) l.push(['set_vel', [s, t, k, p.v[i]]]); if (p.p[i] !== before.p[i]) l.push(['set_prob', [s, t, k, p.p[i]]]);
      if (p.r[i] !== before.r[i]) l.push(['set_roll', [s, t, k, p.r[i]]]); if (hasShift && p.s[i] !== before.s[i]) l.push(['set_shift', [s, t, k, p.s[i]]]); }
    for (let t = 0; t < NT; t++) if (p.len[t] !== before.len[t]) l.push(['set_len', [s, t, p.len[t]]]);
    if (p.sh !== before.sh) l.push(['set_shuffle', [s, p.sh]]);
    eng.batch(l); persist(); draw();
  }
  function loadAll(pats) { // replace every slot: [{v,p,r,s,len,sh,name}]
    for (let i = 0; i < NS; i++) st.pats[i] = Object.assign(blank(), pats[i] ? JSON.parse(JSON.stringify(pats[i])) : {});
    const l = []; for (let i = 0; i < NS; i++) syncSlot(i, l); eng.batch(l); persist(); drawAll();
  }
  const tools = h('div', { class: 'sq-tools' }, playBtn, recBtn, tempoK, shufK, h('div', { class: 'sq-sep' }), ...modeBtns, h('div', { class: 'sq-sep' }), ...pageBtns,
    h('div', { style: { flex: 1 } }), nameEl,
    h('button', { class: 'sq-btn sm', onclick: () => { clip = JSON.parse(JSON.stringify(P())); } }, 'COPY'),
    h('button', { class: 'sq-btn sm', onclick: () => clip && edit((p) => Object.assign(p, JSON.parse(JSON.stringify(clip)))) }, 'PASTE'),
    h('button', { class: 'sq-btn sm', onclick: () => edit((p) => Object.assign(p, blank())) }, 'CLEAR'));

  // ---- grid
  const grid = h('div', { class: 'sq-grid' });
  let cells = [], lens = [], mBtns = [], sBtns = [], heads = [];
  function build() {
    grid.innerHTML = ''; cells = []; lens = []; mBtns = []; sBtns = []; heads = [];
    grid.style.gridTemplateColumns = `118px 26px 26px 44px repeat(${perPage}, 1fr)`;
    grid.append(h('div', { class: 'sq-hd' }, 'TRACK'), h('div', { class: 'sq-hd' }, 'M'), h('div', { class: 'sq-hd' }, 'S'), h('div', { class: 'sq-hd' }, 'LEN'));
    for (let k = 0; k < perPage; k++) { const e = h('div', { class: 'sq-hd num' + (k % 4 === 0 ? ' beat' : '') }, page * perPage + k + 1); heads.push(e); grid.append(e); }
    tracks.forEach((tr, t) => {
      const lab = h('button', { class: 'sq-track', style: { '--tc': tr.color }, onclick: () => audition(t) }, tr.name);
      const m = h('button', { class: 'sq-ms', onclick: () => { st.mutes ^= 1 << t; eng.call('set_mutes', st.mutes, st.solos); persist(); drawMS(); } }, 'M');
      const s = h('button', { class: 'sq-ms s', onclick: () => { st.solos ^= 1 << t; eng.call('set_mutes', st.mutes, st.solos); persist(); drawMS(); } }, 'S');
      const len = h('div', { class: 'sq-len', title: 'Track length (drag / wheel) — polymeter' });
      const chg = (d) => edit((p) => p.len[t] = clamp(p.len[t] + d, 1, steps));
      len.addEventListener('wheel', (e) => { e.preventDefault(); chg(e.deltaY < 0 ? 1 : -1); }, { passive: false });
      let dy = null; len.addEventListener('pointerdown', (e) => { len.setPointerCapture(e.pointerId); dy = e.clientY; });
      len.addEventListener('pointermove', (e) => { if (dy === null || Math.abs(e.clientY - dy) < 6) return; chg(e.clientY < dy ? 1 : -1); dy = e.clientY; });
      len.addEventListener('pointerup', () => dy = null);
      mBtns.push(m); sBtns.push(s); lens.push(len); grid.append(lab, m, s, len);
      const row = [];
      for (let k = 0; k < perPage; k++) {
        const step = page * perPage + k;
        const c = h('div', { class: 'sq-cell' + (k % 4 === 0 ? ' beat' : ''), style: { '--tc': tr.color } });
        c.addEventListener('pointerdown', (e) => { e.preventDefault(); clickCell(t, step, e.shiftKey); });
        c.addEventListener('contextmenu', (e) => e.preventDefault());
        row.push(c); grid.append(c);
      }
      cells.push(row);
    });
  }
  function clickCell(t, s, shift) {
    edit((p) => {
      const i = t * steps + s;
      if (mode === 0) p.v[i] = shift ? (p.v[i] === 127 ? 0 : 127) : p.v[i] ? 0 : 100;
      else if (mode === 1) { if (!p.v[i]) p.v[i] = 100; p.p[i] = { 100: 75, 75: 50, 50: 25, 25: 100 }[p.p[i]] || 100; }
      else if (mode === 2) { if (!p.v[i]) p.v[i] = 100; p.r[i] = (p.r[i] + 1) % 6; }
      else { if (!p.v[i]) p.v[i] = 100; const seqS = [0, 2, 4, 6, -6, -4, -2]; p.s[i] = seqS[(seqS.indexOf(p.s[i]) + 1) % seqS.length] ?? 0; }
    });
    if (!playing && P().v[t * steps + s]) audition(t, P().v[t * steps + s] / 127);
  }
  const rollTxt = ['', '×2', '×3', '×4', '×6', '×8'];
  function draw() {
    const p = P();
    tracks.forEach((_, t) => {
      lens[t].textContent = p.len[t];
      for (let k = 0; k < perPage; k++) {
        const s = page * perPage + k, i = t * steps + s, v = p.v[i], c = cells[t][k];
        c.className = 'sq-cell' + (k % 4 === 0 ? ' beat' : '') + (v ? ' on' : '') + (v >= 127 ? ' acc' : '') + (s >= p.len[t] ? ' out' : '') + (cur[t] === s ? ' cur' : '');
        c.textContent = !v ? '' : mode === 1 ? (p.p[i] < 100 ? p.p[i] + '%' : '') : mode === 2 ? rollTxt[p.r[i]] : mode === 3 ? (p.s[i] ? (p.s[i] > 0 ? '+' : '') + p.s[i] : '') : (p.r[i] ? rollTxt[p.r[i]] : p.p[i] < 100 ? '?' : p.s[i] ? '~' : '');
      }
    });
  }
  function drawMS() { mBtns.forEach((b, t) => b.classList.toggle('on', !!(st.mutes >> t & 1))); sBtns.forEach((b, t) => b.classList.toggle('on', !!(st.solos >> t & 1))); }
  function drawAll() { slotBtns.forEach((b, i) => { b.classList.toggle('sel', i === st.slot); b.classList.toggle('has', st.pats[i].v.some((x) => x)); }); nameEl.textContent = `PATTERN ${st.slot + 1}${P().name ? ' // ' + P().name : ''}`; shufK.set(P().sh); draw(); drawMS(); }
  build();
  const el = h('div', { class: 'sq' }, tools, h('div', { class: 'sq-slots' }, h('span', { class: 'sq-lbl' }, 'SLOT'), ...slotBtns), grid,
    h('div', { class: 'sq-help' }, 'Click a step to set it, shift-click for an accent. CHANCE / ROLL' + (hasShift ? ' / SHIFT' : '') + ' modes set per-step probability, ratchets' + (hasShift ? ' and micro-timing' : '') + '. Drag or scroll LEN for polymeter. Click a track name to hear it.'));
  drawAll();
  let lastRec = -1, playSlot = -1;
  function status(uiSteps, playingSlot, recorded) {
    let changed = false;
    for (let t = 0; t < NT; t++) if (cur[t] !== uiSteps[t]) { cur[t] = uiSteps[t]; changed = true; }
    if (playingSlot !== playSlot) { playSlot = playingSlot; slotBtns.forEach((b, i) => b.classList.toggle('play', i === playSlot)); }
    if (changed) {
      draw(); const any = cur.find((x) => x >= 0);
      if (any !== undefined && pages > 1 && playing && st.slot === playSlot) { const pg = Math.floor(cur[0] / perPage); if (pg >= 0 && pg !== page && follow) { page = pg; pageBtns.forEach((b, j) => b.classList.toggle('on', j === pg)); build(); draw(); } }
      heads.forEach((hd, k) => hd.classList.toggle('cur', cur.includes(page * perPage + k)));
    }
    if (rec && recorded !== lastRec && lastRec >= 0 && playSlot >= 0) {
      eng.read('vel_ptr', [playSlot], NT * steps, true).then((v) => { const p = st.pats[playSlot]; for (let i = 0; i < NT * steps; i++) p.v[i] = v[i]; persist(); drawAll(); });
    }
    lastRec = recorded;
  }
  let follow = true;
  return { el, status, bootCalls, setPlay, loadAll, isPlaying: () => playing, state: st, slot: () => st.slot };
}
