"""Mod Evolução dos espers: as regras em C (native/src/magitek_mods.c) contra um modelo em Python escrito à parte."""
import ctypes as C, json, os, random, shutil, subprocess, sys
from pathlib import Path
import pytest

RAIZ = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(RAIZ / "tools"), str(RAIZ / "tools/descomp"), str(RAIZ / "tools/mods")]
import evolucao_espers as mod
import magimod

pytestmark = pytest.mark.skipif(not os.environ.get("MAGITEK_TEST_ROM"), reason="precisa de MAGITEK_TEST_ROM")
MARCA = b"ESP"


@pytest.fixture(scope="module")
def banca():
    import conferidor
    rom = conferidor.le_rom()
    nova = bytearray(rom)
    for t in json.loads((mod.MOD / "mod.json").read_text(encoding="utf-8"))["options"][1]["patches"]:
        pos, novos = magimod.coberto(t, rom)
        for p, b in zip(pos, novos):
            nova[p] = b
    lib = C.CDLL(str(RAIZ / "native/build/libmagitek.so")); nova = bytes(nova)

    def roda(com_mod, w, chama):
        m = (C.c_uint8 * 0x20000).from_buffer(bytearray(w))
        chama(lib, m, nova if com_mod else rom)
        return bytearray(m)
    return rom, roda


def progresso(r, w):
    """Sorteia pontos e escolhas; às vezes sem a marca, como num save antigo."""
    pontos = [r.choice((0, 9, 10, 29, 30, 59, 60, 99, 100, r.randrange(101))) for _ in range(27)]
    escolhas = r.randbytes(12)
    w[0x1E1D:0x1E38] = bytes(pontos); w[0x1E70:0x1E7C] = escolhas; w[0x1E7C:0x1E7F] = MARCA
    if r.random() < .15:
        w[0x1E7C + r.randrange(3)] ^= 1
        return [0] * 27, bytes(12)
    return pontos, escolhas


def casas(esper, pontos, escolhas):
    if esper not in mod.ARVORES:
        return []
    arv, nivel = mod.ARVORES[esper], sum(pontos[esper] >= d for d in mod.DEGRAUS)
    ef = list(arv[0])
    for n in range(2, min(nivel, 4) + 1):
        ef += arv[2 * n - 3 + (escolhas[4 * (n - 2) + esper // 8] >> esper % 8 & 1)]
    return ef + (arv[7] if nivel == 5 else [])


def w16(m, a): return m[a] | m[a + 1] << 8


def test_ficha(banca):
    rom, roda = banca
    r = random.Random(1)
    for i in range(1500):
        w = bytearray(r.randbytes(0x20000)); quem = r.randrange(16); f = 0x1600 + 37 * quem
        w[f] = r.randrange(16); w[f + 8] = r.randrange(1, 100)
        w[f + 0x1A:f + 0x1E] = bytes(r.randrange(20, 129) for _ in range(4))
        w[f + 0x1E] = r.choice((*mod.ARVORES, *mod.ARVORES, r.randrange(27), 255))
        w[f + 0x1F:f + 0x25] = bytes(r.choice((255, r.randrange(256))) for _ in range(6))
        pontos, escolhas = progresso(r, w)
        ef = casas(w[f + 0x1E], pontos, escolhas)
        o = bytearray(w)
        if w[f] < 14:
            for k, taxa in enumerate(list(mod.CRESCIMENTO.values())[w[f]]):
                o[f + 0x1A + k] = min(128, rom[0x2D7CA6 + 22 * w[f] + k] + (w[f + 8] * taxa >> 4))
        for t, v in ef:
            if t < 0x80:
                o[f + 0x1A + 3 - (t - 0x40) // 2] += v
        ficha = lambda lib, m, rom: lib.mg_c2_equip_update(m, rom, quem)
        antes, depois = roda(False, o, ficha), roda(True, w, ficha)
        for t, v in ef:
            if 0x80 <= t < 0xC0:
                antes[0x1120 + t] |= v
        d5 = antes[0x11D5]
        for onde, (meio, quarto, oitavo) in ((f + 12, (8, 4, 0x10)), (f + 16, (0x40, 0x20, 0x80))):
            antes[onde] = antes[onde] & 0x3F | (0x80 if d5 & meio else 0x40 if d5 & quarto else 0xC0 if d5 & oitavo else 0)
        assert antes[0x11A0:0x11E0] == depois[0x11A0:0x11E0], (i, w[f], w[f + 8], ef)
        antes[f + 0x1A:f + 0x1E] = w[f + 0x1A:f + 0x1E]            # os atributos guardados não mudam
        assert antes[0x1600:0x1E1D] == depois[0x1600:0x1E1D] and depois[0x1E80:0x2000] == w[0x1E80:0x2000] and depois[0x1E40:0x1E70] == w[0x1E40:0x1E70]
        if w[f + 0x1E] < 27:
            assert depois[0x1E7C:0x1E7F] == MARCA and list(depois[0x1E1D:0x1E38]) == pontos and depois[0x1E70:0x1E7C] == escolhas


def test_pontos_da_luta(banca):
    _, roda = banca
    r = random.Random(2)
    for i in range(600):
        w = bytearray(r.randbytes(0x20000)); quem = r.randrange(12); f = 37 * r.randrange(16)
        esper = r.randrange(27); w[0xFB] = r.choice((0, 1, 2, 10, r.randrange(256))); lista = 0x1A6E + 54 * quem
        w[0xF4], w[0xF5] = lista & 255, lista >> 8
        pontos, escolhas = progresso(r, w)
        antes = roda(False, w, lambda lib, m, rom: lib.mg_c2_esper_teach(m, rom, esper))
        depois = roda(True, w, lambda lib, m, rom: (lib.mg_c2_esper_teach(m, rom, esper), lib.mg_mod_esper_points(m, esper, w[0xFB])))
        assert antes[0x1600:0x1E1D] == depois[0x1600:0x1E1D]                                     # as magias seguem a regra original
        pontos[esper] = min(100, pontos[esper] + w[0xFB])
        assert list(depois[0x1E1D:0x1E38]) == pontos and depois[0x1E70:0x1E7F] == escolhas + MARCA, i


def test_golpe(banca):
    _, roda = banca
    r = random.Random(3)
    for i in range(1500):
        w = bytearray(r.randbytes(0x20000)); x = r.randrange(10) * 2; f = 37 * r.randrange(16)
        if x < 8:
            w[0x3010 + x], w[0x3011 + x] = f & 255, f >> 8
        w[0x161E + f] = r.choice((*mod.ARVORES, *mod.ARVORES, r.randrange(27), 255))
        w[0x11A1] = r.choice((0, 4, 1, 5, 255)); w[0x11A2] = r.randrange(256); w[0x11A3] = r.randrange(256); w[0x11A4] = r.randrange(256)
        if r.random() < .5: w[0x11B1] = 0xF0 | w[0x11B1]
        pontos, escolhas = progresso(r, w)
        antes = roda(False, w, lambda lib, m, rom: lib.mg_c2_damage_relics(m, x))
        depois = roda(True, w, lambda lib, m, rom: (lib.mg_c2_damage_relics(m, x), lib.mg_mod_esper_damage(m, rom, x)))
        oitavos = 0
        cura = w[0x11A4] & 1; fisico = w[0x11A2] & 1 and not w[0x11A3] & 0x80
        for t, v in casas(w[0x161E + f], pontos, escolhas) if x < 8 else []:
            if t == 0xC1 and fisico and not cura or t == 0xC2 and cura: oitavos += v
            if t == 0xC3 and not cura and w[0x11A1] & v: oitavos += 2
        d = w16(antes, 0x11B0)
        assert w16(depois, 0x11B0) == min(0xFFFF, d + (d >> 3) * oitavos), (i, x, oitavos)


def test_jogo_novo_zera(banca):
    _, roda = banca
    w = bytearray(b"\xAA" * 0x20000); w[0] = w[1] = 0
    depois = roda(True, w, lambda lib, m, rom: lib.mg_c0_chests_clear(m, rom))
    assert not any(depois[0x1E40:0x1E80]) and depois[0x1E3F] == depois[0x1E80] == 0xAA


@pytest.mark.skipif(not shutil.which("ca65"), reason="precisa do cc65")
def test_mod_corresponde_a_fonte():
    subprocess.run([sys.executable, str(RAIZ / "tools/mods/evolucao_espers.py"), "--rom", os.environ["MAGITEK_TEST_ROM"], "--confere"], check=True)
