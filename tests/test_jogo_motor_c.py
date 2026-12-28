"""O motor em C dentro do programa (jogo/motor_c.c): monta, entra no lugar do emulador e volta, com a mesma memoria."""
import os
import re
import shutil
import subprocess
from pathlib import Path

import pytest

RAIZ = Path(__file__).resolve().parents[1]
ROM = os.environ.get("MAGITEK_TEST_ROM")
JOGO = RAIZ / "jogo"
AVISOS = "AVISOS=-Wall -Wextra -Wno-format-truncation -Werror"


@pytest.fixture(scope="module")
def pronto():
    if shutil.which("pkg-config") is None or subprocess.run(["pkg-config", "--exists", "sdl2"]).returncode:
        pytest.skip("precisa da SDL2")
    subprocess.run(["make", "-C", JOGO, "-j4", AVISOS, "all", "build/confere_motor"], check=True, capture_output=True, text=True)
    return JOGO / "build"


def test_programa_sem_codigo_gpl():
    """O programa e MIT: nenhum dos arquivos antigos de native/, marcados como GPL-3.0, pode entrar nele."""
    seco = subprocess.run(["make", "-C", JOGO, "-n", "-B", "all"], check=True, capture_output=True, text=True).stdout
    fila = [(JOGO / c).resolve() for c in re.findall(r"\S+\.c\b", seco)]
    vistos = set()
    while fila:
        f = fila.pop()
        if f in vistos:
            continue
        vistos.add(f)
        texto = f.read_text(encoding="utf-8", errors="replace")
        assert "GPL-3.0-only" not in texto, f
        for nome in re.findall(r'#include "([^"]+)"', texto):
            for pasta in (f.parent, RAIZ / "native/include", RAIZ / "oracle/lakesnes"):
                if (pasta / nome).exists():
                    fila.append((pasta / nome).resolve())
                    break
    assert {"magitek_c0.c", "magitek_game.c", "magitek_hw.h"} <= {f.name for f in vistos}


def test_monta(pronto):
    assert (pronto / "magitek").exists()


@pytest.mark.skipif(not ROM, reason="defina MAGITEK_TEST_ROM")
def test_troca_com_o_emulador(pronto, tmp_path):
    """Dois pontos da abertura, guardados pelo emulador: dali os dois motores andam juntos, com a WRAM igual."""
    pontos = [tmp_path / "a.state", tmp_path / "b.state"]
    (tmp_path / "r").write_text(f"700\n6 A\n400\nguarda {pontos[0]}\n6 A\n5000\nguarda {pontos[1]}\n")
    ambiente = dict(os.environ, SDL_VIDEODRIVER="dummy")
    subprocess.run([pronto / "magitek", ROM, "--dados", tmp_path / "d", "--sem-gravar", "--roteiro", tmp_path / "r"], check=True, capture_output=True, env=ambiente)
    r = subprocess.run([pronto / "confere_motor", ROM, "240", *pontos], capture_output=True, text=True)
    assert r.returncode == 0 and "2 estados, o C entrou em 2, iguais ate o fim 2, volta igual 2" in r.stdout, r.stdout


@pytest.mark.skipif(not ROM, reason="defina MAGITEK_TEST_ROM")
def test_liga_e_guarda(pronto, tmp_path):
    """Ligar o console ja no motor em C, guardar um ponto e voltar a ele."""
    ponto = tmp_path / "c.state"
    (tmp_path / "r").write_text(f"700\n6 A\n400\nmotor\nguarda {ponto}\n100\nestado {ponto}\n5\nmotor\n")
    ambiente = dict(os.environ, SDL_VIDEODRIVER="dummy")
    r = subprocess.run([pronto / "magitek", ROM, "--dados", tmp_path / "d", "--sem-gravar", "--motor-c", "--roteiro", tmp_path / "r"], capture_output=True, text=True, env=ambiente)
    assert r.returncode == 0 and r.stdout.count("motor: C") == 2, r.stdout + r.stderr
