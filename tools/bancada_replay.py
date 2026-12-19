"""Reproduz um pacote da Bancada FF6 no mesmo nucleo LakeSnes da pagina (compilado nativo) e levanta,
quadro a quadro, mapas, batalhas e inimigos. Nao grava nem publica nada do jogo: so ids, enderecos e contagens.

Construir o nucleo:  gcc -O2 -shared -fPIC -I oracle/lakesnes -o bancada/build/libbench.so bancada/bench_ff6.c oracle/lakesnes/*.c
Uso:  python3 -I tools/bancada_replay.py LIB ROM PACOTE.zip [--trecho N] [--json SAIDA] [--png-dir DIR --png-every Q]

Fontes dos enderecos (USA 1.0): 1F64 mapa (9 bits); 11E0 formacao pedida; 2001+2*slot id do monstro em batalha e
3BFC+2*slot PV atual, 3C24+2*slot PV maximo (native/src/magitek_battle.c, C2:2C9D); tabela de monstros CF:0000
(32 bytes, PV em +8); nomes de monstros CF:C050 (10 bytes, texto FF6)."""
import argparse, ctypes as C, io, json, re, sys, zipfile, zlib

BTN = ["B", "Y", "SELECT", "START", "UP", "DOWN", "LEFT", "RIGHT", "A", "X", "L", "R"]


def ff6_text(b):
    out = []
    for v in b:
        if 0x80 <= v <= 0x99: out.append(chr(ord('A') + v - 0x80))
        elif 0x9A <= v <= 0xB3: out.append(chr(ord('a') + v - 0x9A))
        elif 0xB4 <= v <= 0xBD: out.append(chr(ord('0') + v - 0xB4))
        elif v == 0xBE: out.append('!')
        elif v == 0xBF: out.append('?')
        elif v == 0xC1: out.append(':')
        elif v == 0xC3: out.append("'")
        elif v == 0xC4: out.append('-')
        elif v == 0xC5: out.append('.')
        elif v == 0xFF: out.append(' ')
        else: out.append('~')
    return ''.join(out).strip()


class Core:
    def __init__(self, lib, rom):
        self.l = C.CDLL(lib)
        L = self.l
        L.bench_alloc.restype = C.c_void_p; L.bench_alloc.argtypes = [C.c_uint32]
        for f in ("bench_load_rom", "bench_load_sram", "bench_state_load"): getattr(L, f).argtypes = [C.c_void_p, C.c_uint32]
        L.bench_set_buttons.argtypes = [C.c_uint32]
        for f in ("bench_wram", "bench_pixels", "bench_sram_dump", "bench_state_dump"): getattr(L, f).restype = C.c_void_p
        assert self._give(L.bench_load_rom, rom) == 1, "ROM recusada"

    def _give(self, fn, b):
        p = self.l.bench_alloc(len(b)); C.memmove(p, b, len(b)); return fn(p, len(b))

    def load_state(self, b): return self._give(self.l.bench_state_load, b)
    def load_sram(self, b): return self._give(self.l.bench_load_sram, b)
    def reset(self): self.l.bench_reset()
    def frame(self, mask): self.l.bench_set_buttons(mask); self.l.bench_run_frame()
    def wram(self): return C.string_at(self.l.bench_wram(), 0x20000)
    def sram(self):
        n = self.l.bench_sram_size(); return C.string_at(self.l.bench_sram_dump(), n)
    def state(self):
        n = self.l.bench_state_size(); return C.string_at(self.l.bench_state_dump(), n)
    def pixels(self): return C.string_at(self.l.bench_pixels(), 256 * 224 * 4)


def parse_trecho(txt):
    ev, frames = [], None
    for l in txt.splitlines():
        m = re.match(r"# fim quadros=(\d+)", l)
        if m: frames = int(m.group(1))
        if not l or l[0] == "#": continue
        a, e, *bs = l.split(); ev.append((int(a), int(e), sum(1 << BTN.index(x) for x in bs)))
    masks = [0] * (frames or 0)
    for a, e, k in ev:
        for f in range(a, min(e, len(masks))): masks[f] |= k
    return masks


def write_png(path, rgba):
    raw = b"".join(b"\0" + rgba[y * 1024:(y + 1) * 1024] for y in range(224))
    ch = lambda t, d: len(d).to_bytes(4, "big") + t + d + zlib.crc32(t + d).to_bytes(4, "big")
    open(path, "wb").write(b"\x89PNG\r\n\x1a\n" + ch(b"IHDR", (256).to_bytes(4, "big") + (224).to_bytes(4, "big") + bytes([8, 6, 0, 0, 0]))
                           + ch(b"IDAT", zlib.compress(raw, 6)) + ch(b"IEND", b""))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("lib"); ap.add_argument("rom"); ap.add_argument("pacote")
    ap.add_argument("--trecho", type=int); ap.add_argument("--json")
    ap.add_argument("--png-dir"); ap.add_argument("--png-every", type=int, default=0)
    ap.add_argument("--png-at", default="", help="quadros separados por virgula")
    ap.add_argument("--state-out")
    a = ap.parse_args()
    rom = open(a.rom, "rb").read()
    assert zlib.crc32(rom) == 0xA27F1C7A, "ROM nao e a USA 1.0"
    z = zipfile.ZipFile(a.pacote)
    names = sorted(n for n in z.namelist() if re.fullmatch(r"trecho-\d{3}\.txt", n))
    if a.trecho: names = ["trecho-%03d.txt" % a.trecho]
    names_rom = [ff6_text(rom[0xFC050 + 10 * i:0xFC050 + 10 * i + 10]) for i in range(384)]
    hp_rom = [rom[0xF0000 + 32 * i + 8] | rom[0xF0000 + 32 * i + 9] << 8 for i in range(384)]
    png_at = {int(x) for x in a.png_at.split(",") if x}
    report = {"pacote": a.pacote.split("/")[-1], "trechos": []}
    # Um so nucleo para o pacote inteiro, como na pagina: o estado do LakeSnes nao guarda tudo, e carregar um
    # estado num nucleo novo diverge (visto em 2026-12-19). Os trechos rodam em ordem; --trecho so filtra o relatorio.
    core = Core(a.lib, rom)
    all_names = sorted(n for n in z.namelist() if re.fullmatch(r"trecho-\d{3}\.txt", n))
    for n in all_names:
        quiet = n not in names
        k = n[7:10]; txt = z.read(n).decode()
        masks = parse_trecho(txt)
        ini = [x for x in z.namelist() if x.startswith("trecho-%s-inicio" % k)]
        kind = "frio"
        if ini and ini[0].endswith(".state"): assert core.load_state(z.read(ini[0])) == 1; kind = "estado"
        elif ini and ini[0].endswith(".srm"): core = Core(a.lib, rom); assert core.load_sram(z.read(ini[0])) == 1; kind = "srm"
        elif n != all_names[0]: core = Core(a.lib, rom)
        maps, battles = [], []
        prev_map = None; prev_sig = None; damaged = False
        for f, m in enumerate(masks):
            core.frame(m)
            w = core.wram()
            mp = (w[0x1F64] | w[0x1F65] << 8) & 0x1FF
            if mp != prev_map: maps.append({"q": f, "mapa": mp}); prev_map = mp
            ids = [w[0x2001 + 2 * s] | w[0x2002 + 2 * s] << 8 for s in range(6)]
            hp = [w[0x3BFC + 2 * s] | w[0x3BFD + 2 * s] << 8 for s in range(6)]
            mhp = [w[0x3C24 + 2 * s] | w[0x3C25 + 2 * s] << 8 for s in range(6)]
            # inicio de batalha: ids e PV de monstros recem-carregados da tabela (PV atual = PV max = PV da ROM).
            # Conta de novo quando muda o grupo ou quando o mesmo grupo volta a ficar todo com PV cheio depois de dano.
            live = [s for s in range(6) if ids[s] < 384 and mhp[s] and mhp[s] == hp_rom[ids[s]]]
            sig = tuple((ids[s], mhp[s]) for s in live)
            full = bool(live) and all(hp[s] == mhp[s] for s in live)
            if full and (sig != prev_sig or damaged):
                fid = w[0x11E0] | w[0x11E1] << 8
                battles.append({"q": f, "formacao": fid, "mapa": mp,
                                "inimigos": [{"id": i, "nome": names_rom[i], "pv": x} for i, x in sig]})
                damaged = False
            if live and not full and sig == prev_sig: damaged = True
            if live: prev_sig = sig
            if a.png_dir and ((a.png_every and f % a.png_every == 0) or f in png_at):
                write_png("%s/t%s-q%06d.png" % (a.png_dir, k, f), core.pixels())
        sr = core.sram()
        if a.state_out: open(a.state_out, "wb").write(core.state())
        t = {"trecho": int(k), "inicio": kind, "quadros": len(masks), "wram_crc_final": "%08X" % zlib.crc32(core.wram()),
             "sram_crc_final": "%08X" % zlib.crc32(sr), "mapas": maps, "batalhas": battles}
        if "save-atual.srm" in z.namelist() and n == all_names[-1]:
            t["save_do_pacote_igual"] = z.read("save-atual.srm") == sr
        if not quiet: report["trechos"].append(t)
    s = json.dumps(report, ensure_ascii=False, indent=1)
    if a.json: open(a.json, "w", encoding="utf-8").write(s)
    print(s)


if __name__ == "__main__":
    main()
