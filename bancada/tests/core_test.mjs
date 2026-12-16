// Teste do nucleo wasm da Bancada FF6 em Node (sem navegador). Uso: node tests/core_test.mjs core.wasm ROM
import fs from 'node:fs'; import crypto from 'node:crypto';
const [,, wasmPath, romPath] = process.argv;
const sha = b => crypto.createHash('sha256').update(b).digest('hex');
async function inst() {
  let I; const m = await WebAssembly.compile(fs.readFileSync(wasmPath));
  const wasi = { fd_write(fd, iov, n, nw) { const dv = new DataView(I.exports.memory.buffer); let t = 0; for (let i = 0; i < n; i++) t += dv.getUint32(iov + i * 8 + 4, true); dv.setUint32(nw, t, true); return 0; }, fd_close: () => 0, fd_seek: () => 0, fd_fdstat_get: () => 0 };
  I = await WebAssembly.instantiate(m, { wasi_snapshot_preview1: wasi });
  I.exports._initialize(); return I;
}
const put = (I, b) => { const p = I.exports.bench_alloc(b.length); new Uint8Array(I.exports.memory.buffer, p, b.length).set(b); return p; };
const get = (I, p, n) => new Uint8Array(I.exports.memory.buffer, p, n).slice();
const rom = fs.readFileSync(romPath);
let fails = 0; const ok = (c, msg) => { console.log((c ? 'OK   ' : 'FALHA'), msg); if (!c) fails++; };
const run = (I, n, mask = 0) => { I.exports.bench_set_buttons(mask); for (let i = 0; i < n; i++) I.exports.bench_run_frame(); };
const wram = I => get(I, I.exports.bench_wram(), 0x20000);

const A = await inst(); ok(A.exports.bench_load_rom(put(A, rom), rom.length) === 1, 'ROM carregada');
run(A, 600);
const px = get(A, A.exports.bench_pixels(), 256 * 224 * 4); ok(px.some(v => v !== 0 && v !== 255), 'imagem com conteudo no quadro 600');
ok(A.exports.bench_sram_size() === 8192, 'save do cartucho tem 8192 bytes');
const sr = get(A, A.exports.bench_sram_dump(), 8192);
const stN = A.exports.bench_state_size(); ok(stN > 200000, 'estado instantaneo: ' + stN + ' bytes');
const st = get(A, A.exports.bench_state_dump(), stN);

// determinismo: estado salvo, 120 quadros com botoes, volta ao estado, repete -> mesma WRAM
run(A, 120, 1 << 8); const w1 = sha(wram(A));
ok(A.exports.bench_state_load(put(A, st), st.length) === 1, 'estado carregado de volta');
run(A, 120, 1 << 8); ok(sha(wram(A)) === w1, 'mesmos 120 quadros depois de recarregar o estado: WRAM identica');
// estado entra em outra instancia e segue igual
const B = await inst(); B.exports.bench_load_rom(put(B, rom), rom.length);
ok(B.exports.bench_state_load(put(B, st), st.length) === 1, 'estado carregado em instancia nova');
run(B, 120, 1 << 8); ok(sha(wram(B)) === w1, 'instancia nova chega a mesma WRAM');
// save do cartucho: round trip
const C = await inst(); C.exports.bench_load_rom(put(C, rom), rom.length);
const fake = new Uint8Array(8192).map((_, i) => (i * 7) & 255);
ok(C.exports.bench_load_sram(put(C, fake), 8192) === 1, 'save de 8 KB aceito');
ok(sha(get(C, C.exports.bench_sram_dump(), 8192)) === sha(fake), 'save gravado = save carregado (ida e volta)');
ok(C.exports.bench_load_sram(put(C, new Uint8Array(100)), 100) === 0, 'save de tamanho errado recusado');
ok(C.exports.bench_state_load(put(C, new Uint8Array(500)), 500) === 0, 'estado invalido recusado');
console.log(JSON.stringify({ wram600_sha: sha(wram(A)).slice(0, 16), sramZero: sr.every(v => v === 0) }));
process.exit(fails ? 1 : 0);
