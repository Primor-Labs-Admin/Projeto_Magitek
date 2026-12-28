#!/usr/bin/env python3
"""Joga batalhas inteiras no motor (magitek_battle_frame) e confere a WRAM, quadro a quadro, com o que o jogo original deixou.

O jogador e um sorteio: a cada menu aberto, da uma ordem qualquer das que o personagem tem. Os graficos (C2:6411) so sao
anotados; cada volta do laco vale um quadro. A luta vai do preparo (C2:0000) ate a ficha dos personagens gravada de volta,
com experiencia, itens e dinheiro. A luta N usa a formacao N, com um grupo inventado.

    MAGITEK_TEST_ROM=... python3 tools/descomp/batalha.py [--lutas 512] [--desde 0] [--quadros 20000] [--contra COMMIT]

O resumo de todos os quadros ate cada multiplo de 500 tem de ser o de tests/gabaritos/lutas.tsv, gravado enquanto o codigo
original ainda rodava aqui. --contra compara, byte a byte, com o motor de outro commit: mostra o quadro e o lugar."""
import argparse, ctypes as C, hashlib, multiprocessing, random, sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
import conferidor as K
from magitek.native_host import MagitekNativeHost

GABARITO, POSTO = K.RAIZ / "tests/gabaritos/lutas.tsv", 500
GRAFICOS = C.CFUNCTYPE(None, C.c_void_p, C.c_void_p, C.c_uint8)


class Frente(C.Structure):
    _fields_ = [("graphics", GRAFICOS), ("user", C.c_void_p), ("frames", C.c_uint)]


def le_gabarito():
    with open(GABARITO, encoding="utf-8") as f: return dict(l.rstrip("\n").split("\t") for l in f)


class Batalha:
    def __init__(self, wram, rom, nome="", contra=None, so=None):
        """nome: a linha do gabarito que vale para esta luta; contra: libmagitek.so de referencia, no lugar dele."""
        self.rom, self.n = rom, MagitekNativeHost(so) if so else MagitekNativeHost()
        self.n.load_wram(wram); self.n.set_context(4, 0)
        self.w = self.n.state.wram
        self.gfx = []; self.gancho = GRAFICOS(lambda _u, _w, c: self.gfx.append(c))
        self.frente = Frente(self.gancho, None, 1); self.fim = C.c_int(0); self.quadros = self.partes = 0
        self.resumo, self.linha, self.nome = hashlib.blake2b(digest_size=6), [], nome
        self.certos = le_gabarito().get(nome, "").split() if nome and not contra else None
        self.outra = Batalha(wram, rom, so=contra) if contra else None
        l = self.n.lib
        l.magitek_battle_frame.argtypes = [C.c_void_p, C.c_void_p, C.c_size_t, C.c_void_p, C.c_void_p]
        l.magitek_battle_begin.argtypes = [C.c_void_p, C.c_void_p, C.c_size_t, C.c_void_p]
        l.magitek_battle_player_order.argtypes = [C.c_void_p, C.c_uint, C.c_uint8, C.c_uint8, C.c_uint16]

    def ordem(self, ator, comando, golpe, alvos):
        if self.outra: self.outra.ordem(ator, comando, golpe, alvos)
        return self.n.lib.magitek_battle_player_order(C.byref(self.n.state), ator, comando, golpe, alvos)

    def poe(self, e, v):
        """Muda a memoria da luta, dos dois lados se houver dois."""
        self.w[e] = v
        if self.outra: self.outra.poe(e, v)

    def confere(self, rc, ultimo=False):
        """Soma a WRAM (menos a pilha), os pedidos de grafico e o fim da luta ao resumo; devolve a diferenca, se for hora de olhar."""
        w = bytes(self.w); self.resumo.update(w[:0x100] + w[0x200:] + bytes(self.gfx) + bytes((rc == 2,)))
        if self.outra:
            o = bytes(self.outra.w)
            if w[:0x100] != o[:0x100] or w[0x200:] != o[0x200:] or self.gfx != self.outra.gfx:
                return f"certo/C {[f'{e:04X}:{o[e]:02X}/{w[e]:02X}' for e in range(K.WRAM) if o[e] != w[e] and not 0x100 <= e < 0x200][:12]} graficos {self.outra.gfx}/{self.gfx}"
        if self.quadros % POSTO == 0 or ultimo:
            self.linha.append(f"{self.quadros}:{self.resumo.hexdigest()}"); i = len(self.linha) - 1
            if self.certos is not None and (i >= len(self.certos) or self.certos[i] != self.linha[i]):
                return f"diferente do original entre os quadros {max(0, self.quadros - 1) // POSTO * POSTO} e {self.quadros}: {self.linha[i]}, gabarito {self.certos[i:i + 1]}"

    def prepara(self):
        """O preparo da luta, a partir da memoria do campo."""
        if self.outra: self.outra.prepara()
        self.gfx.clear(); rc = self.n.lib.magitek_battle_begin(C.byref(self.n.state), self.rom, len(self.rom), C.byref(self.frente))
        assert rc == 1, f"o motor recusou o preparo: {rc}"
        return self.confere(rc)

    def quadro(self):
        """Uma volta. Devolve o codigo do motor e a primeira diferenca, se houver."""
        if self.outra: self.outra.quadro()
        self.gfx.clear(); self.quadros += 1; formacao = bytes(self.w[0x11E0:0x11E2])
        rc = self.n.lib.magitek_battle_frame(C.byref(self.n.state), self.rom, len(self.rom), C.byref(self.frente), C.byref(self.fim))
        self.partes += rc != 2 and bytes(self.w[0x11E0:0x11E2]) != formacao             # a ultima batalha emenda uma na outra
        return rc, self.confere(rc, rc == 2)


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
        if r.random() < .002: bat.poe(0x2F45, r.random() < .3)    # segura ou solta L+R
        rc, dif = bat.quadro()
        if dif or rc == 2: return bat.fim.value, ordens, dif
    return None, ordens, None


def luta(rom, s, contra=None):
    """A luta N: a mesma aqui, no gabarito e nos testes."""
    r = random.Random(s)
    return Batalha(monta(rom, s % 512, r), rom, f"luta {s}", contra), r


def uma(a):
    s, quadros, contra = a; b, r = luta(K.le_rom_uma(), s, contra)
    dif = b.prepara(); fim, ordens, dif = (0, 0, dif) if dif else joga(b, r, quadros)
    print(f"luta {s}: {b.quadros} quadros, {ordens} ordens, {b.partes + 1} parte(s), fim {fim}{' DIFERENCA ' + dif if dif else ''}", flush=True)
    return bool(dif)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--lutas", type=int, default=512); ap.add_argument("--desde", type=int, default=0); ap.add_argument("--quadros", type=int, default=20000); ap.add_argument("--contra", metavar="COMMIT")
    o = ap.parse_args(); contra = o.contra and K.monta(o.contra)
    with multiprocessing.Pool() as pool: ruins = sum(pool.imap_unordered(uma, [(s, o.quadros, contra) for s in range(o.desde, o.desde + o.lutas)]))
    print(f"{o.lutas} lutas, {ruins} com diferenca")
    return bool(ruins)


if __name__ == "__main__": sys.exit(main())
