#!/usr/bin/env python3
"""Roda a mesma batalha nos dois lados, quadro a quadro, e compara a WRAM inteira.

De um lado o motor (magitek_battle_frame), do outro o laco original C2:0019 no nucleo 65816. O
jogador e um sorteio: a cada menu aberto, da uma ordem qualquer das que o personagem tem.
Os graficos (C2:6411) so sao anotados; cada volta vale um quadro. A luta vai do preparo (C2:0000) ate a
ficha dos personagens gravada de volta, com experiencia, itens e dinheiro.

    MAGITEK_TEST_ROM=... python3 tools/descomp/batalha.py [wram.bin] [--lutas 20] [--desde 0] [--quadros 20000]

Sem wram.bin, a luta N usa a formacao N com um grupo inventado, e os dois lados fazem o preparo.
wram.bin: 128 KiB de memoria do jogo dentro de uma batalha. Nao vai para o repositorio."""
import argparse, ctypes as C, random, sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
import conferidor as K
from magitek.native_host import MagitekNativeHost

COMECO, PARTE, LACO, FIM = 0xC20000, 0xC20016, 0xC20019, 0xC247ED
TESTE_FIM, NOVA_PARTE, ACABOU, SEGUE = 0x0081, 0x0016, 0x00CA, 0xFFFF
GRAFICOS = C.CFUNCTYPE(None, C.c_void_p, C.c_void_p, C.c_uint8)
CONTINUA = 0


class Frente(C.Structure):
    _fields_ = [("graphics", GRAFICOS), ("user", C.c_void_p), ("frames", C.c_uint)]


class Batalha:
    def __init__(self, wram, rom, orac):
        self.rom, self.orac, self.n = rom, orac, MagitekNativeHost()
        self.n.load_wram(wram); self.n.set_context(4, 0)
        self.w = self.n.state.wram                                   # lado C
        self.o = (C.c_uint8 * K.WRAM).from_buffer_copy(wram)        # lado original
        self.gfx = []; self.gancho = GRAFICOS(lambda _u, _w, c: self.gfx.append(c))
        self.frente = Frente(self.gancho, None, 1); self.fim = C.c_int(0); self.quadros = self.partes = 0
        l = self.n.lib
        l.magitek_battle_frame.argtypes = [C.c_void_p, C.c_void_p, C.c_size_t, C.c_void_p, C.c_void_p]
        l.magitek_battle_begin.argtypes = [C.c_void_p, C.c_void_p, C.c_size_t, C.c_void_p]
        l.magitek_battle_player_order.argtypes = [C.c_void_p, C.c_uint, C.c_uint8, C.c_uint8, C.c_uint16]

    def original(self, pc):
        q = K.Regs(m8=1, x8=1, db=0x7E, clock=1); self.o[0x1F3:0x1F6] = K.VOLTA_DO_FIM
        st = self.orac.rotina_run(self.rom, self.o, pc, C.byref(q), None, 3000000)
        assert not st, f"o original nao terminou: codigo {st}, acesso {q.bad:x}"
        return q.pc, list(q.gfx[:q.ngfx])

    def ordem(self, ator, comando, golpe, alvos):
        r = self.n.lib.magitek_battle_player_order(C.byref(self.n.state), ator, comando, golpe, alvos)
        if r == 1:                                                   # a mesma ordem no lado original
            for e in (*range(0x2BAE, 0x2BCE), 0x7B80): self.o[e] = self.w[e]
        return r

    def diferenca(self, pedidos):
        a, b = bytes(self.o), bytes(self.w)
        if a[:0x100] != b[:0x100] or a[0x200:] != b[0x200:] or pedidos != self.gfx:
            dif = [f"{e:04X}:{a[e]:02X}/{b[e]:02X}" for e in range(K.WRAM) if a[e] != b[e] and not 0x100 <= e < 0x200]
            return f"original/C {dif[:12]} graficos {pedidos}/{self.gfx}"

    def prepara(self):
        """O preparo da luta nos dois lados, a partir da memoria do campo."""
        self.gfx.clear(); rc = self.n.lib.magitek_battle_begin(C.byref(self.n.state), self.rom, len(self.rom), C.byref(self.frente))
        assert rc == 1, f"o motor recusou o preparo: {rc}"
        return self.diferenca(self.original(COMECO)[1])

    def quadro(self):
        """Uma volta dos dois lados. Devolve o codigo do motor e a primeira diferenca, se houver."""
        self.gfx.clear(); self.quadros += 1
        rc = self.n.lib.magitek_battle_frame(C.byref(self.n.state), self.rom, len(self.rom), C.byref(self.frente), C.byref(self.fim))
        pc, pedidos = self.original(LACO)
        if pc == TESTE_FIM:
            pc, mais = self.original(FIM); pedidos += mais
            if pc == NOVA_PARTE: self.partes += 1
            if pc in (NOVA_PARTE, SEGUE): pedidos += self.original(PARTE if pc == NOVA_PARTE else 0xC20084)[1]
        if (pc == ACABOU) != (rc == 2): return rc, f"fim da luta: original em {pc:04X}, motor {rc}"
        return rc, self.diferenca(pedidos)


def monta(rom, formacao, r):
    """Memoria do campo com um grupo inventado, pronta para a formacao pedida. So precisa da ROM."""
    w = bytearray(K.WRAM); w[0x3EE0:0x3EE3] = b"\xff" * 3; w[0x0205:0x0211] = b"\xff" * 12
    for e in (0x11E0, 0x3ED4): w[e:e + 2] = formacao.to_bytes(2, "little")
    nivel = r.randrange(8, 75); w[0x021E] = r.randrange(60); w[0x1A6D] = 1
    for c in range(14):
        p, b, pv, pm = 0x2D7CA0 + 22 * c, 0x1600 + 37 * c, 40 + nivel * r.randrange(20, 90), nivel * 8
        w[b], w[b + 1], w[b + 8] = c, c, nivel; w[b + 2:b + 8] = bytes(r.randrange(0x80, 0x9A) for _ in range(6))
        for d, v in ((9, pv), (11, pv), (13, pm), (15, pm)): w[b + d:b + d + 2] = v.to_bytes(2, "little")
        w[b + 0x16:b + 0x1A] = rom[p + 2:p + 6]; w[b + 0x1A:b + 0x1E] = rom[p + 6:p + 10]; w[b + 0x1E] = 0xFF; w[b + 0x1F:b + 0x25] = rom[p + 15:p + 21]
        if r.random() < .3: w[b + 0x23] = r.randrange(0xB0, 0xE6)              # uma reliquia qualquer
    aux = 0xF5900 + 4 * formacao                                            # convidados da formacao: ganham as duas ultimas fichas
    if rom[aux + 1] & 0x80:
        novos = [i for i in (rom[0x10FD04 + 24 * rom[aux + 2] + 5 * n] & 0x3F for n in range(4)) if 13 < i < 0x3F]
        for n, i in enumerate(dict.fromkeys(novos)): b = 0x1600 + 37 * (14 + n % 2); w[b:b + 37] = w[0x1600:0x1625]; w[b] = i
    if formacao == 0x1D7: w[0x0205:0x0211] = bytes(r.sample(range(12), 12))  # a fila da ultima batalha
    for i, c in enumerate(r.sample(range(12), r.randrange(1, 5))): w[0x1850 + c] = 0x41 | i << 3 | r.randrange(2) << 5
    for e in range(0x1A6E, 0x1A6E + 54 * 12): w[e] = r.choice((0, 255))
    for i in range(256): w[0x1869 + i], w[0x1969 + i] = (0xE7 + i, 9) if i < 0x18 else (255, 0)
    w[0x1CF7] = w[0x1D28] = w[0x1D4C] = 255; w[0x1D29:0x1D2C] = b"\xff" * 3; w[0x1D2C:0x1D4C] = bytes(r.randrange(256) for _ in range(32))
    w[0x1D4D] = r.randrange(6); w[0x1860] = 200
    return bytes(w)


def joga(bat, r, quadros):
    """Da ordens sorteadas ate o fim da luta. Devolve (codigo do fim, ordens dadas, diferenca)."""
    w, ordens = bat.w, 0
    for _ in range(quadros):
        for ator in range(4):
            x = 2 * ator
            if w[0x3AA0 + x] & 0x85 != 0x85 or not w[0x32CC + x] & 0x80 or r.random() > .05: continue
            menu = [c for c in (w[0x202E + 12 * ator + 3 * i] for i in range(4)) if c < 0x1E and c not in (0x12, 0x18)]
            c = r.choice(menu or [0]); golpe = 0xFF
            magias = [w[0x208E + 0x13C * ator + 4 * i] for i in range(1, 55)]
            if c in (2, 0x17): golpe = r.choice([m for m in magias if m < 0x36] or [0])
            elif c == 0x01: golpe = r.choice([w[0x2686 + 5 * i] for i in range(256) if 0xE7 <= w[0x2686 + 5 * i] < 0xFF] or [0xE8])
            elif c in (7, 0x0A, 0x1D): golpe = r.randrange(3)
            elif c == 9: golpe = r.choice((0xA3, 0xA4, 0xA7, 0xA8))
            elif c in (0x0C, 0x10, 0x13, 0x0F): golpe = r.randrange(8)
            inimigos = [1 << 8 + i for i in range(6) if w[0x3AA8 + 2 * i] & 1 and not w[0x3EEC + 2 * i] & 0xC2]
            aliado = 1 << r.randrange(4)
            alvos = aliado if c == 1 or (c in (2, 0x17) and golpe >= 0x2D) else r.choice(inimigos or [0x100])
            ordens += bat.ordem(ator, c, golpe, alvos) == 1
        if r.random() < .002: w[0x2F45] = bat.o[0x2F45] = r.random() < .3    # segura ou solta L+R
        rc, dif = bat.quadro()
        if dif or rc == 2: return bat.fim.value, ordens, dif
    return None, ordens, None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("wram", type=Path, nargs="?"); ap.add_argument("--lutas", type=int, default=20); ap.add_argument("--desde", type=int, default=0); ap.add_argument("--quadros", type=int, default=20000)
    o = ap.parse_args(); rom, orac = K.le_rom(), K.compila_oraculo(); wram = o.wram and o.wram.read_bytes(); ruins = 0
    for s in range(o.desde, o.desde + o.lutas):
        r = random.Random(s); w = bytearray(wram or monta(rom, s % 512, r)); w[0xBE] = r.randrange(256)
        b = Batalha(bytes(w), rom, orac); dif = None if wram else b.prepara()
        fim, ordens, dif = (0, 0, dif) if dif else joga(b, r, o.quadros); ruins += bool(dif)
        print(f"luta {s}: {b.quadros} quadros, {ordens} ordens, {b.partes + 1} parte(s), fim {fim}{' DIFERENCA ' + dif if dif else ''}", flush=True)
    print(f"{o.lutas} lutas, {ruins} com diferenca")
    return bool(ruins)


if __name__ == "__main__": sys.exit(main())
