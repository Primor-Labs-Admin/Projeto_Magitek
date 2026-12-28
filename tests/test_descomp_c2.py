"""Cada rotina em C e batalhas inteiras contra o que o codigo original da ROM deixou, gravado em tests/gabaritos/ (precisa da ROM e de um compilador C)."""
import ctypes as C
import os, random, shutil, sys, tempfile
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
    assert s["casos"] == min(300, t["vezes"] or 300)


def test_conferidor_acusa_diferenca(conf):
    """Controle negativo: a funcao errada para o endereco tem de ser reprovada."""
    t = next(t for t in K.ROTINAS if t["func"] == "love_release")
    assert "resultado diferente" in conf.confere(dict(t, func="charm_release"), 5, conf.chave(t))["erro"]


def test_conferidor_acusa_sorteio_mudado(conf):
    """Se os casos mudam, o gabarito nao serve, e isso tem de ser dito."""
    t = next(t for t in K.ROTINAS if t["func"] == "love_release")
    assert "casos sorteados mudaram" in conf.confere(dict(t, prep=lambda k: k.w.__setitem__(0x100, 1)), 5, conf.chave(t))["erro"]


def test_conferidor_mostra_onde(conf):
    """Contra outra montagem do C a diferenca aparece byte a byte."""
    t = next(t for t in K.ROTINAS if t["func"] == "love_release")
    copia = Path(tempfile.mkdtemp()) / "outra.so"; shutil.copy(K.RAIZ / "native/build/libmagitek.so", copia)
    c = K.Conferidor(conf.rom, copia)
    assert not c.confere(t, 5)["erro"]
    certo = c.certo.roda
    c.certo.roda = lambda t, _nome, *o: certo(t, "mg_c2_charm_release", *o)
    assert "WRAM certa/C ['" in c.confere(t, 5)["erro"]


def test_conferidor_acusa_escrita_no_console(conf):
    """Controle negativo nos menus: o som errado nao muda a WRAM, so o registro de escritas."""
    t = next(t for t in K.ROTINAS if t["func"] == "sound_menu" and t["k"] == 0x22)
    assert "resultado diferente" in conf.confere(dict(t, k=0x21), 5, conf.chave(t))["erro"]


@pytest.mark.parametrize("numero", [0, 7, 58, 66, 101, 154, 213, 280, 333, 384, 391, 440, 473, 504, 511])
def test_batalha_inteira_igual_a_original(conf, numero):
    """O motor joga a luta toda, com ordens sorteadas, e a WRAM bate a cada quadro. As 1.024: tools/descomp/batalha.py --lutas 1024."""
    b, r = L.luta(conf.rom, numero)
    assert not (dif := b.prepara()), f"preparo: {dif}"
    fim, _ordens, dif = L.joga(b, r, 20000)
    assert not dif and fim, f"quadro {b.quadros}: {dif}"


def test_batalha_acusa_diferenca(conf):
    """Controle negativo: um PV a menos tem de aparecer."""
    b, r = L.luta(conf.rom, 7)
    assert not b.prepara()
    b.w[0x3BF4 + 8] ^= 1
    assert L.joga(b, r, 20000)[2]


def test_ultima_batalha_troca_de_parte(conf):
    """As quatro partes seguidas, com os inimigos sempre por um fio."""
    r = random.Random(1)
    b = L.Batalha(L.monta(conf.rom, 0x1D7, r), conf.rom, "ultima batalha")
    assert not (dif := b.prepara()), dif
    fim = None
    while fim is None and b.quadros < 20000:
        for x in range(20):                            # grupo com vida cheia, inimigos com 1
            b.poe(0x3BF4 + x, 0x0F if x % 2 and x < 8 else 1 if not x % 2 and x >= 8 else 0)
        fim, _ordens, dif = L.joga(b, r, 20)
        assert not dif, f"parte {b.partes + 1}, quadro {b.quadros}: {dif}"
    assert b.partes == 3 and fim


def test_controlador_joga_ate_o_fim(conf):
    """magitek_encounter_frame: MG_ENC_START prepara a luta e MG_ENC_RUN a leva ate as recompensas."""
    r = random.Random(7)
    b = L.Batalha(L.monta(conf.rom, 7, r), conf.rom)
    f = b.n.lib.magitek_encounter_frame; f.restype = C.c_int
    f.argtypes = [C.c_void_p, C.c_void_p, C.c_void_p, C.c_size_t, C.c_uint16, C.c_uint, C.c_void_p, C.c_void_p]
    e, golpe, d = Encounter(), Hit(), C.c_int(); e.phase = 1
    antes = bytes(b.w)[0x1860:0x1863]
    assert f(C.byref(b.n.state), C.byref(e), conf.rom, len(conf.rom), 0, 14, C.byref(golpe), C.byref(d)) == 2 and e.phase == 2
    for _ in range(4000):
        for ator in range(4): b.n.lib.magitek_battle_player_order(C.byref(b.n.state), ator, 0, 0xFF, 0x3F00)
        rc = f(C.byref(b.n.state), C.byref(e), conf.rom, len(conf.rom), 0, 13, C.byref(golpe), C.byref(d))
        assert rc in (2, 4)
        if rc == 4: break
    assert rc == 4 and e.phase == 3 and d.value > 0
    if d.value == 1: assert bytes(b.w)[0x1860:0x1863] != antes      # o dinheiro entrou


def test_quadro_recusa_entradas_invalidas():
    n = L.MagitekNativeHost(); f = n.lib.magitek_battle_frame; f.restype = C.c_int
    f.argtypes = [C.c_void_p, C.c_void_p, C.c_size_t, C.c_void_p, C.c_void_p]
    fim = C.c_int(); rom = bytes(0x300000); s = C.byref(n.state)
    n.set_context(4, 0); antes = bytes(n.state)
    assert f(s, rom, 100, None, C.byref(fim)) == f(s, None, len(rom), None, C.byref(fim)) == f(s, rom, len(rom), None, None) == -1
    assert f(s, b"MGAS" + rom[4:], len(rom), None, C.byref(fim)) == -1 and bytes(n.state) == antes
    n.set_context(2, 0)
    assert f(s, rom, len(rom), None, C.byref(fim)) == -1
