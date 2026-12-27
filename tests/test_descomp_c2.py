"""Cada rotina de magitek_c2*.c, e batalhas inteiras, contra o codigo original da ROM (precisa da ROM e de um compilador C)."""
import ctypes as C
import os, random, sys
from pathlib import Path
import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/descomp"))
import batalha as L
import conferidor as K
from test_mgas_encounter import Encounter, Hit

pytestmark = pytest.mark.skipif(not os.environ.get("MAGITEK_TEST_ROM"), reason="precisa de MAGITEK_TEST_ROM")


@pytest.fixture(scope="module")
def conf():
    return K.Conferidor(K.le_rom())


@pytest.mark.parametrize("t", K.ROTINAS, ids=lambda t: f"{t['end']:06X}_{t['func']}")
def test_igual_a_original(conf, t):
    s = conf.confere(t, 300)
    assert not s["erro"], s["erro"]
    assert s["iguais"] == 300


def test_conferidor_acusa_diferenca(conf):
    """Controle negativo: a funcao errada para o endereco tem de ser reprovada."""
    t = dict(next(t for t in K.ROTINAS if t["func"] == "love_release"), func="charm_release")
    assert conf.confere(t, 5)["erro"]


@pytest.mark.parametrize("formacao", [0, 7, 58, 66, 101, 154, 213, 280, 333, 384, 391, 440, 473, 504, 511])
def test_batalha_inteira_igual_a_original(conf, formacao):
    """O motor joga a luta toda, com ordens sorteadas, e a WRAM bate a cada quadro."""
    r = random.Random(formacao)
    b = L.Batalha(L.monta(conf.rom, conf.orac, formacao, r), conf.rom, conf.orac)
    fim, _ordens, dif = L.joga(b, r, 4000)
    assert not dif, f"quadro {b.quadros}: {dif}"
    assert fim or b.quadros == 4000


def test_batalha_acusa_diferenca(conf):
    """Controle negativo: um PV a menos de um lado so tem de aparecer."""
    r = random.Random(7)
    b = L.Batalha(L.monta(conf.rom, conf.orac, 7, r), conf.rom, conf.orac)
    b.w[0x3BF4 + 8] ^= 1
    assert L.joga(b, r, 1)[2]


def test_controlador_joga_ate_o_fim(conf):
    """magitek_encounter_frame com MG_ENC_RUN leva a mesma luta ao fim."""
    r = random.Random(7)
    b = L.Batalha(L.monta(conf.rom, conf.orac, 7, r), conf.rom, conf.orac)
    f = b.n.lib.magitek_encounter_frame; f.restype = C.c_int
    f.argtypes = [C.c_void_p, C.c_void_p, C.c_void_p, C.c_size_t, C.c_uint16, C.c_uint, C.c_void_p, C.c_void_p]
    e, golpe, d = Encounter(), Hit(), C.c_int(); e.phase = 2
    for _ in range(4000):
        for ator in range(4): b.n.lib.magitek_battle_player_order(C.byref(b.n.state), ator, 0, 0xFF, 0x3F00)
        rc = f(C.byref(b.n.state), C.byref(e), conf.rom, len(conf.rom), 0, 13, C.byref(golpe), C.byref(d))
        assert rc in (2, 3)
        if rc == 3: break
    assert rc == 3 and d.value > 0


def test_quadro_recusa_entradas_invalidas():
    n = L.MagitekNativeHost(); f = n.lib.magitek_battle_frame; f.restype = C.c_int
    f.argtypes = [C.c_void_p, C.c_void_p, C.c_size_t, C.c_void_p, C.c_void_p]
    fim = C.c_int(); rom = bytes(0x300000); s = C.byref(n.state)
    n.set_context(4, 0); antes = bytes(n.state)
    assert f(s, rom, 100, None, C.byref(fim)) == f(s, None, len(rom), None, C.byref(fim)) == f(s, rom, len(rom), None, None) == -1
    assert f(s, b"MGAS" + rom[4:], len(rom), None, C.byref(fim)) == -1 and bytes(n.state) == antes
    n.set_context(2, 0)
    assert f(s, rom, len(rom), None, C.byref(fim)) == -1
