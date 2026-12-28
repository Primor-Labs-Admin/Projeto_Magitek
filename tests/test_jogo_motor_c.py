"""O jogo em C dentro do programa (jogo/motor_c.c): monta sem nada do emulador, anda como o original e guarda pontos."""
import os
import re
import shutil
import struct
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
    subprocess.run(["make", "-C", JOGO, "-j4", AVISOS, "all", "build/confere_motor", "build/confere_ponto"], check=True, capture_output=True, text=True)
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
            for pasta in (f.parent, RAIZ / "native/include"):
                if (pasta / nome).exists():
                    fila.append((pasta / nome).resolve())
                    break
    assert {"magitek_c0.c", "magitek_game.c", "magitek_hw.h"} <= {f.name for f in vistos}


def test_sem_emulador(pronto):
    """O LakeSnes fica so nas ferramentas de conferencia: nem os processadores, nem o video, nem o audio dele entram no programa."""
    seco = subprocess.run(["make", "-C", JOGO, "-n", "-B", "all"], check=True, capture_output=True, text=True).stdout
    assert "video.c" in seco and "chip_som.c" in seco and "lakesnes" not in seco
    for f in [*JOGO.glob("*.c"), *JOGO.glob("*.h")]:
        assert not re.search(r'#include "(snes|cpu|spc|ppu|apu|dsp|dma|cart)\.h"|lakesnes/', f.read_text(encoding="utf-8")), f
    if shutil.which("nm") is None:
        pytest.skip("precisa do nm")
    nomes = {n: subprocess.run(["nm", pronto / n], check=True, capture_output=True, text=True).stdout for n in ("magitek", "confere_motor")}
    for funcao in ("cpu_doOpcode", "spc_doOpcode", "ppu_runLine", "dsp_cycle", "snes_runFrame"):
        assert funcao in nomes["confere_motor"] and funcao not in nomes["magitek"]


def test_video_e_som_iguais():
    """Sem ROM: memorias e registradores sorteados, cada ponto da imagem e cada amostra iguais aos do LakeSnes."""
    if shutil.which("make") is None or shutil.which("gcc") is None:
        pytest.skip("precisa de make e gcc")
    subprocess.run(["make", "-C", JOGO, "-j4", "SDL_CFLAGS=", "build/confere_maquina"], check=True, capture_output=True, text=True)
    r = subprocess.run([JOGO / "build/confere_maquina", "60"], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout


def roda(pronto, tmp_path, roteiro):
    (tmp_path / "r").write_text(roteiro)
    r = subprocess.run([pronto / "magitek", ROM, "--dados", tmp_path / "d", "--sem-gravar", "--roteiro", tmp_path / "r"], capture_output=True, text=True, env=dict(os.environ, SDL_VIDEODRIVER="dummy"))
    assert r.returncode == 0, r.stdout + r.stderr
    return r.stdout


@pytest.mark.skipif(not ROM, reason="defina MAGITEK_TEST_ROM")
def test_anda_como_o_original(pronto, tmp_path):
    """Dois pontos da abertura: dali o jogo em C e a ROM no emulador andam juntos, com a WRAM igual."""
    pontos = [tmp_path / "a.state", tmp_path / "b.state"]
    roda(pronto, tmp_path, f"700\n6 A\n400\nguarda {pontos[0]}\n6 A\n5000\nguarda {pontos[1]}\n")
    for p in pontos:                                                       # o emulador so conhece o estado, sem o diario
        d = p.read_bytes()
        if d.startswith(b"MAGITEK PONTO 1"):
            tamanho = struct.unpack_from("<I", d, 20)[0]
            assert tamanho
            p.write_bytes(d[36:36 + tamanho])
    r = subprocess.run([pronto / "confere_motor", ROM, "240", *pontos], capture_output=True, text=True)
    assert r.returncode == 0 and "2 estados, o C entrou em 2, iguais ate o fim 2, volta igual 2" in r.stdout, r.stdout


@pytest.mark.skipif(not ROM, reason="defina MAGITEK_TEST_ROM")
def test_ponto_no_meio(pronto):
    """Desde ligar o console, com cenas e conversas no caminho: cada ponto abre com a WRAM, o video e o som iguais."""
    r = subprocess.run([pronto / "confere_ponto", ROM, "3000", "-"], capture_output=True, text=True)
    m = re.search(r"(\d+) pontos iguais \((\d+) no meio de algo\), 0 diferentes", r.stdout)
    assert r.returncode == 0 and m and int(m[1]) == 30 and int(m[2]) > 0, r.stdout


@pytest.mark.skipif(not ROM, reason="defina MAGITEK_TEST_ROM")
def test_liga_e_guarda(pronto, tmp_path):
    """Guardar um ponto, voltar a ele e seguir: a mesma memoria de quem nao parou."""
    ponto, a, b = (tmp_path / n for n in ("c.state", "a.wram", "b.wram"))
    saida = roda(pronto, tmp_path, f"700\n6 A\n400\nmotor\nguarda {ponto}\n100\nwram {a}\nestado {ponto}\n100\nwram {b}\nmotor\n")
    assert saida.count("motor: C") == 2
    da, db = a.read_bytes(), b.read_bytes()
    assert len(da) == 0x20000 and [i for i in range(0x20000) if da[i] != db[i] and not 0x15f0 <= i < 0x1600] == []
