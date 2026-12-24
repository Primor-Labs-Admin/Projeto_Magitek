// Reproduz um pacote da Bancada FF6 no nucleo wasm (LakeSnes) e mede o que a gravacao cobre.
// Uso: node tools/gravacao_cobertura.mjs PASTA_DO_PACOTE ROM core.wasm SAIDA.json
// Saida: so numeros, ids e booleanos (sem ROM, sem save, sem dados do jogo).
import fs from 'node:fs'; import crypto from 'node:crypto';
const [,, pkg, romPath, wasmPath, outPath] = process.argv;
const BTN = ["B","Y","SELECT","START","UP","DOWN","LEFT","RIGHT","A","X","L","R"];
let I; const m = await WebAssembly.compile(fs.readFileSync(wasmPath));
I = await WebAssembly.instantiate(m, { wasi_snapshot_preview1: { fd_write(fd, iov, n, nw) { const dv = new DataView(I.exports.memory.buffer); let t = 0; for (let i = 0; i < n; i++) t += dv.getUint32(iov + i * 8 + 4, true); dv.setUint32(nw, t, true); return 0; }, fd_close: () => 0, fd_seek: () => 0, fd_fdstat_get: () => 0 } });
I.exports._initialize();
const rom = fs.readFileSync(romPath), p0 = I.exports.bench_alloc(rom.length); new Uint8Array(I.exports.memory.buffer, p0, rom.length).set(rom);
if (I.exports.bench_load_rom(p0, rom.length) !== 1) throw new Error('ROM recusada');
const txt = fs.readFileSync(pkg + '/trecho-002.txt', 'utf8').split('\n'); const ev = [], marks = []; let total = 0;
for (const l of txt) { let r; if ((r = /^# quadro (\d+): (.*)/.exec(l))) marks.push([+r[1], r[2]]); else if ((r = /^# fim quadros=(\d+)/.exec(l))) total = +r[1]; else if (l && l[0] !== '#') { const [a, e, ...b] = l.trim().split(/\s+/); ev.push([+a, +e, b.reduce((s, x) => s | 1 << BTN.indexOf(x), 0)]); } }
const mask = new Uint16Array(total); for (const [a, e, k] of ev) for (let f = a; f < Math.min(e, total); f++) mask[f] |= k;
const W = () => new Uint8Array(I.exports.memory.buffer, I.exports.bench_wram(), 0x20000);
const le = (w, p, n = 2) => { let v = 0; for (let i = n - 1; i >= 0; i--) v = v * 256 + w[p + i]; return v; };
const snap = w => { const chars = {}; for (let i = 0; i < 16; i++) { const p = 0x1600 + 37 * i; if (w[p] !== 0xff && w[p] < 0x40) chars[i] = { actor: w[p], lv: w[p+8], hp: le(w, p+9), mp: le(w, p+13), xp: le(w, p+17, 3), esper: w[p+30], eq: [...w.slice(p+31, p+37)].join(','), cmd: [...w.slice(p+2, p+6)].join(',') }; }
  const inv = {}; for (let i = 0; i < 256; i++) if (w[0x1869+i] !== 0xff && w[0x1969+i]) inv[w[0x1869+i]] = w[0x1969+i];
  return { map: le(w, 0x82) & 0x3ff, gil: le(w, 0x1860, 3), steps: le(w, 0x1866, 3), inv, chars, flags: w.slice(0x1dc9, 0x1e1d).slice() }; };
const log = [], btn = Object.fromEntries(BTN.map(b => [b, 0])); let prev = null, pm = 0; const t0 = Date.now();
for (let f = 0; f < total; f++) {
  I.exports.bench_set_buttons(mask[f]); I.exports.bench_run_frame();
  for (let b = 0; b < 12; b++) if ((mask[f] >> b & 1) && !(pm >> b & 1)) btn[BTN[b]]++; pm = mask[f];
  if (f % 20 === 19 || f === total - 1) {
    const s = snap(W()); if (prev) { const d = [];
      if (s.map !== prev.map) d.push(['mapa', prev.map, s.map]); if (s.gil !== prev.gil) d.push(['gil', prev.gil, s.gil]); if (s.steps !== prev.steps) d.push(['passos', prev.steps, s.steps]);
      const ik = new Set([...Object.keys(s.inv), ...Object.keys(prev.inv)]); for (const k of ik) if (s.inv[k] !== prev.inv[k]) d.push(['item', +k, (prev.inv[k] || 0) + '>' + (s.inv[k] || 0)]);
      let fl = 0; for (let i = 0; i < s.flags.length; i++) if (s.flags[i] !== prev.flags[i]) fl++; if (fl) d.push(['flags_evento', fl, 0]);
      for (const [i, c] of Object.entries(s.chars)) { const p = prev.chars[i]; if (!p) { d.push(['personagem_novo', +i, c.actor]); continue; }
        for (const k of ['lv', 'xp', 'esper', 'eq', 'cmd']) if (c[k] !== p[k]) d.push([k, +i, c[k]]);
        if (c.hp < p.hp) d.push(['hp_baixou', +i, c.hp]); if (c.hp > p.hp) d.push(['hp_subiu', +i, c.hp]); if (c.mp < p.mp) d.push(['mp_baixou', +i, c.mp]); }
      if (d.length) log.push([f, d]); }
    prev = s; }
}
const sha = b => crypto.createHash('sha256').update(b).digest('hex'), sram = new Uint8Array(I.exports.memory.buffer, I.exports.bench_sram_dump(), I.exports.bench_sram_size()).slice();
const rec = fs.readFileSync(pkg + '/save-atual.srm'); const fin = snap(W());
fs.writeFileSync(outPath, JSON.stringify({ pacote: pkg.split('/').pop(), quadros: total, segundos: Math.round((Date.now() - t0) / 1000), srm_reproduzido_igual_ao_gravado: sha(sram) === sha(rec), sram_sha256: sha(sram), wram_sha256_final: sha(W()), botoes_apertados: btn, marcas: marks, final: { map: fin.map, gil: fin.gil, steps: fin.steps, itens_distintos: Object.keys(fin.inv).length, chars: fin.chars }, eventos: log }));
console.log('ok', total, 'quadros em', Math.round((Date.now() - t0) / 1000), 's; srm igual:', sha(sram) === sha(rec));
