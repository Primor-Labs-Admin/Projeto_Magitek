"""Cada rotina de magitek_c2.c contra a rotina original da ROM (precisa da ROM e de um compilador C)."""
import os, sys
from pathlib import Path
import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/descomp"))
import conferidor as K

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
