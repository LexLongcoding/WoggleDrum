// Generic AudioWorklet host for an instrument engine compiled to WebAssembly.
// The wasm exports: init(sr), process(n), out_l(), out_r(); optional in_ptr(), status(), status_len().
// Messages: {t:'c', f, a} calls an export; {t:'b', l:[[f,a],...]} calls several in order.
class WasmInstrument extends AudioWorkletProcessor {
  constructor(options) {
    super();
    const mod = new WebAssembly.Module(options.processorOptions.wasm);
    const imports = {};
    for (const im of WebAssembly.Module.imports(mod)) {
      if (im.kind !== 'function') continue;
      (imports[im.module] = imports[im.module] || {})[im.name] = im.name === 'proc_exit' ? () => { throw new Error('exit'); }
        : im.name === 'random_get' ? (p, n) => { const b = new Uint8Array(this.e.memory.buffer, p, n); for (let i = 0; i < n; i++) b[i] = Math.random() * 256; return 0; }
        : () => 0;
    }
    this.inst = new WebAssembly.Instance(mod, imports);
    const e = this.e = this.inst.exports;
    if (e._initialize) e._initialize();
    e.init(sampleRate);
    for (const [f, a] of options.processorOptions.boot || []) if (e[f]) e[f](...a);
    this.statusEvery = Math.round(sampleRate / 40);
    this.counter = 0;
    this.port.onmessage = (ev) => {
      const m = ev.data;
      try {
        if (m.t === 'c') { const r = e[m.f](...(m.a || [])); if (m.id !== undefined) this.port.postMessage({ t: 'r', id: m.id, v: r }); }
        else if (m.t === 'b') for (const [f, a] of m.l) e[f](...(a || []));
        else if (m.t === 'rd') { const p = e[m.f](...(m.a || [])); this.port.postMessage({ t: 'r', id: m.id, v: (m.u8 ? new Uint8Array(e.memory.buffer, p, m.n) : new Float32Array(e.memory.buffer, p, m.n)).slice() }); }
        else if (m.t === 'w') new Float32Array(e.memory.buffer, e[m.f](...(m.a || [])) + m.off * 4, m.d.length).set(m.d);
      } catch (err) { this.port.postMessage({ t: 'err', msg: String(err) + ' in ' + (m.f || 'batch') }); }
    };
    this.port.postMessage({ t: 'ready' });
  }
  process(inputs, outputs) {
    const e = this.e, out = outputs[0], n = out[0].length;
    if (e.in_ptr) {
      const inp = inputs[0] && inputs[0][0];
      const dst = new Float32Array(e.memory.buffer, e.in_ptr(), n);
      if (inp) dst.set(inp); else dst.fill(0);
    }
    e.process(n);
    const mem = e.memory.buffer;
    out[0].set(new Float32Array(mem, e.out_l(), n));
    if (out[1]) out[1].set(new Float32Array(mem, e.out_r(), n));
    if (e.status && (this.counter += n) >= this.statusEvery) {
      this.counter = 0;
      const p = e.status();
      this.port.postMessage({ t: 'st', v: new Float32Array(e.memory.buffer, p, e.status_len()).slice() });
    }
    return true;
  }
}
registerProcessor('wasm-instrument', WasmInstrument);
