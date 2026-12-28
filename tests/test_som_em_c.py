"""O programa de som em C (native/src/magitek_spc.c) contra o da ROM: mesma memoria, mesmas escritas no chip."""
import os
import re
import subprocess
from pathlib import Path

import pytest

RAIZ = Path(__file__).resolve().parents[1]
ROM = os.environ.get("MAGITEK_TEST_ROM")

pytestmark = pytest.mark.skipif(not ROM, reason="defina MAGITEK_TEST_ROM")


@pytest.fixture(scope="module")
def confere(tmp_path_factory):
    destino = tmp_path_factory.mktemp("som") / "confere_som"
    lake = RAIZ / "oracle/lakesnes"
    subprocess.run(["cc", "-O2", "-w", "-I", RAIZ / "native/include", "-I", lake, RAIZ / "tools/descomp/confere_som.c", RAIZ / "native/src/magitek_spc.c",
                    lake / "spc.c", lake / "statehandler.c", "-o", destino], check=True)
    return destino


@pytest.mark.parametrize("modo, quantos", [("toca", "500"), ("sorteia", "400")])
def test_igual_ao_original(confere, modo, quantos):
    r = subprocess.run([confere, ROM, modo, quantos], capture_output=True, text=True)
    # musica inventada as vezes prende o proprio original num laco: essas contam a parte
    assert r.returncode == 0 and "DIFERENTE" not in r.stdout, r.stdout
    voltas, presos = map(int, re.search(r"iguais: (\d+) voltas; (\d+) sorteios", r.stdout).groups())
    assert voltas > 40000 and presos <= int(quantos) // 20


def test_acusa_diferenca(confere, tmp_path):
    """Controle negativo: um volume lido errado tem de aparecer."""
    fonte = (RAIZ / "native/src/magitek_spc.c").read_text()
    certo = "M(TEMPO + 1) = 1; M(TEMPO_COUNT) = 0xff;"
    assert certo in fonte
    (tmp_path / "errado.c").write_text(fonte.replace(certo, "M(TEMPO + 1) = 1; M(TEMPO_COUNT) = 0xfe;"))
    lake = RAIZ / "oracle/lakesnes"
    subprocess.run(["cc", "-O2", "-w", "-I", RAIZ / "native/include", "-I", lake, RAIZ / "tools/descomp/confere_som.c", tmp_path / "errado.c",
                    lake / "spc.c", lake / "statehandler.c", "-o", tmp_path / "c"], check=True)
    assert subprocess.run([tmp_path / "c", ROM, "toca", "50"], capture_output=True).returncode == 1
