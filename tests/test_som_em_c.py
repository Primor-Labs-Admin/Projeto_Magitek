"""O programa de som em C (native/src/magitek_spc.c) contra o que o da ROM fez, gravado em tests/gabaritos/som.txt: mesma memoria, mesmas escritas no chip."""
import os
import re
import subprocess
from pathlib import Path

import pytest

RAIZ = Path(__file__).resolve().parents[1]
ROM = os.environ.get("MAGITEK_TEST_ROM")

pytestmark = pytest.mark.skipif(not ROM, reason="defina MAGITEK_TEST_ROM")


def monta(fonte, destino):
    subprocess.run(["cc", "-O2", "-Wall", "-Wextra", "-Werror", "-I", RAIZ / "native/include", RAIZ / "tools/descomp/confere_som.c", fonte, "-o", destino], check=True)
    return destino


@pytest.mark.parametrize("modo, quantos", [("toca", "500"), ("sorteia", "400")])
def test_igual_ao_original(tmp_path, modo, quantos):
    confere = monta(RAIZ / "native/src/magitek_spc.c", tmp_path / "c")
    r = subprocess.run([confere, ROM, modo, quantos, RAIZ / "tests/gabaritos/som.txt"], capture_output=True, text=True, timeout=300)
    # musica inventada as vezes prendia o proprio original num laco: essas contam a parte
    assert r.returncode == 0 and "DIFERENTE" not in r.stdout, r.stdout
    voltas, presos = map(int, re.search(r"iguais: (\d+) voltas; (\d+) sorteios", r.stdout).groups())
    assert voltas > 40000 and presos <= int(quantos) // 20


def test_acusa_diferenca(tmp_path):
    """Controle negativo: um volume lido errado tem de aparecer."""
    fonte = (RAIZ / "native/src/magitek_spc.c").read_text()
    certo = "M(TEMPO + 1) = 1; M(TEMPO_COUNT) = 0xff;"
    assert certo in fonte
    (tmp_path / "errado.c").write_text(fonte.replace(certo, "M(TEMPO + 1) = 1; M(TEMPO_COUNT) = 0xfe;"))
    r = subprocess.run([monta(tmp_path / "errado.c", tmp_path / "c"), ROM, "toca", "500", RAIZ / "tests/gabaritos/som.txt"], capture_output=True, text=True)
    assert r.returncode == 1 and "DIFERENTE" in r.stdout
