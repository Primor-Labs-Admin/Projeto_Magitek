"""Os mods que mudam regras, em C (native/src/magitek_mods.c), contra o codigo original com o mod aplicado na ROM."""
import json
import os
import random
import sys
from pathlib import Path

import pytest

RAIZ = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(RAIZ / "tools"), str(RAIZ / "tools/descomp"), str(RAIZ / "tools/mods")]
pytestmark = pytest.mark.skipif(not os.environ.get("MAGITEK_TEST_ROM"), reason="precisa de MAGITEK_TEST_ROM")

ESPERS = (0, 17, 3, 8)


def com_mod(rom, mod, opcao):
    import magimod
    nova = bytearray(rom)
    m = json.loads((RAIZ / f"jogo/mods/{mod}/mod.json").read_text(encoding="utf-8"))
    for t in next(o for o in m["options"] if o["id"] == opcao)["patches"]:
        pos, novos = magimod.coberto(t, rom)
        for p, b in zip(pos, novos):
            nova[p] = b
    return bytes(nova)


def progresso(k):
    """Espers com arvore, pontos perto dos degraus, e as vezes um save sem a marca."""
    r, w = k.r, k.w
    w[0x1E1D:0x1E38] = bytes(r.choice((0, 9, 10, 29, 30, 59, 60, 99, 100, r.randrange(101))) for _ in range(27))
    w[0x1E70:0x1E7C] = r.randbytes(12)
    w[0x1E7C:0x1E7F] = b"ESP" if r.random() < .85 else r.randbytes(3)
    for i in range(16):
        w[0x161E + 37 * i] = r.choice((*ESPERS, *ESPERS, r.randrange(27), 255))
    for i in range(4):                            # a equipe do menu: gente que existe
        w[0x69 + i] = r.randrange(16)
        w[0x6D + 2 * i], w[0x6E + 2 * i] = (f := 0x1600 + 37 * w[0x69 + i]) & 255, f >> 8
    w[0x28] %= 4
    if w[0x99] > 26 or r.random() < .7:
        w[0x99] = r.choice(ESPERS)
    if r.random() < .7:
        w[0xE0] = r.choice(ESPERS)


def botao_y(k):
    if k.r.random() < .6:
        k.w[0x09] |= 0x40
        k.w[0x4B] = k.r.randrange(5)


# state:77 e a tela do esper no menu, onde se troca a casa da arvore
CASOS = [("correr_sempre", "sim", "step_try", 600), ("esquiva", "sim", "hit_check", 3000), ("esquiva", "sim", "attack_run", 1500),
         ("recompensas", "dobro", "rewards", 600), ("recompensas", "quadruplo", "rewards", 600),
         *[("evolucao_espers", "sim", f, n) for f, n in (("equip_update", 2000), ("rewards", 800), ("attack_run", 2000), ("chests_clear", 20), ("esper_set", 200), ("state:77", 1500))]]


def monta(mod, opcao):
    import conferidor as K
    c = K.Conferidor(K.le_rom_uma())
    limpa = c.rom
    c.rom = com_mod(limpa, mod, opcao)
    c.codigo = c.rom[:0x300000] + c.codigo[len(limpa):] if len(c.codigo) > len(limpa) else c.rom
    c.fora = [(0x1E38, 0x1E40)] if mod == "evolucao_espers" else []
    return K, c


def rotina(K, func, mod):
    func, _, qual = func.partition(":")
    t = dict(next(t for t in K.ROTINAS if t["func"] == func and (not qual or t["k"] == int(qual))))
    antes = t["prep"]

    def prep(k):
        if antes:
            antes(k)
        if mod == "evolucao_espers":
            progresso(k)
        if func.startswith("state"):
            botao_y(k)
    t["prep"] = prep
    return t


@pytest.mark.parametrize("mod, opcao, func, n", CASOS, ids=lambda v: str(v))
def test_igual_ao_original_com_o_mod(mod, opcao, func, n):
    K, c = monta(mod, opcao)
    t = rotina(K, func, mod)
    t["vezes"] = None
    s = c.confere(t, n)
    assert not s["erro"], s["erro"]
    assert s["iguais"] == n


@pytest.mark.parametrize("mod, opcao, func, n", [c for c in CASOS if c[2] not in ("chests_clear")], ids=lambda v: str(v))
def test_o_mod_faz_diferenca(mod, opcao, func, n):
    """Controle negativo: o C sem o mod nao pode bater com o original que tem o mod."""
    K, c = monta(mod, opcao)
    t = rotina(K, func, mod)
    t["vezes"] = None
    c.rom_c = K.le_rom_uma()
    assert c.confere(t, n)["erro"]
