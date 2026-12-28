"""O jogo em C dentro do programa (jogo/motor_c.c): monta sem nada do emulador, anda como o original e guarda pontos."""
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import zipfile
import zlib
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
    subprocess.run(["make", "-C", JOGO, "-j4", AVISOS, "all", "build/confere_motor", "build/confere_ponto", "build/confere_espelho"], check=True, capture_output=True, text=True)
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
    """O emulador saiu do projeto: nem o programa nem as ferramentas trazem processadores emulados."""
    arquivos = subprocess.run(["git", "-C", RAIZ, "ls-files"], check=True, capture_output=True, text=True).stdout.splitlines()
    for nome in arquivos:
        f = RAIZ / nome
        if f.suffix not in (".c", ".h", ".cpp", ".hpp") or not f.exists():
            continue
        texto = f.read_text(encoding="utf-8", errors="replace")
        assert not re.search(r'cpu_doOpcode|cpu_runOpcode|spc_doOpcode|spc_runOpcode|snes_runFrame|#include "(snes|cpu|spc|ppu|apu|dsp|dma|cart)\.h"', texto), nome
    if shutil.which("nm") is None:
        pytest.skip("precisa do nm")
    nomes = subprocess.run(["nm", pronto / "magitek"], check=True, capture_output=True, text=True).stdout
    assert "motor_c_quadro" in nomes and "doOpcode" not in nomes and "runOpcode" not in nomes


def test_video_e_som_iguais():
    """Sem ROM: memorias e registradores sorteados, cada ponto da imagem e cada amostra como no emulador que servia de referencia."""
    if shutil.which("make") is None or shutil.which("gcc") is None:
        pytest.skip("precisa de make e gcc")
    subprocess.run(["make", "-C", JOGO, "-j4", "SDL_CFLAGS=", "build/confere_maquina"], check=True, capture_output=True, text=True)
    saida = subprocess.run([JOGO / "build/confere_maquina", "300"], check=True, capture_output=True, text=True).stdout.splitlines()
    certo = (RAIZ / "tests/gabaritos/maquina.txt").read_text().splitlines()
    assert len(certo) == 300 and [(a, b) for a, b in zip(saida, certo, strict=True) if a != b] == []


def roda(pronto, tmp_path, roteiro):
    (tmp_path / "r").write_text(roteiro)
    r = subprocess.run([pronto / "magitek", ROM, "--dados", tmp_path / "d", "--sem-gravar", "--roteiro", tmp_path / "r"], capture_output=True, text=True, env=dict(os.environ, SDL_VIDEODRIVER="dummy"))
    assert r.returncode == 0, r.stdout + r.stderr
    return r.stdout


@pytest.mark.skipif(not ROM, reason="defina MAGITEK_TEST_ROM")
def test_anda_como_o_original(pronto, tmp_path):
    """Dois pontos da abertura: dali o jogo em C anda como a ROM andou, com a WRAM igual a cada quadro."""
    pontos = [tmp_path / "a.state", tmp_path / "b.state"]
    roda(pronto, tmp_path, f"700\n6 A\n400\nguarda {pontos[0]}\n6 A\n5000\nguarda {pontos[1]}\n")
    for p in pontos:                                                       # so o estado, sem o diario
        d = p.read_bytes()
        if d.startswith(b"MAGITEK PONTO 1"):
            tamanho = struct.unpack_from("<I", d, 20)[0]
            assert tamanho
            p.write_bytes(d[36:36 + tamanho])
    gabarito = RAIZ / "tests/gabaritos/andar.txt"
    r = subprocess.run([pronto / "confere_motor", ROM, gabarito, *pontos], capture_output=True, text=True)
    assert r.returncode == 0 and "2 estados iguais ao original, 0 diferentes, 0 sem gabarito" in r.stdout, r.stdout
    trocado = tmp_path / "trocado.txt"                                     # controle negativo: o ponto b nao anda como o a
    trocado.write_text(gabarito.read_text().replace("a ", "x ").replace("b ", "a ").replace("x ", "b "))
    r = subprocess.run([pronto / "confere_motor", ROM, trocado, *pontos], capture_output=True, text=True)
    assert r.returncode == 1 and r.stdout.count("memoria DIFERENTE") == 2, r.stdout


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


@pytest.mark.skipif(not ROM, reason="defina MAGITEK_TEST_ROM")
def test_gravacao_se_repete(pronto, tmp_path):
    """A gravacao da partida, refeita pela biblioteca do jogador automatico, chega a mesma memoria; uma do tempo do original e recusada."""
    subprocess.run(["make", "-C", JOGO, "-j4", "build/jogador.so"], check=True, capture_output=True, text=True)
    wram, r = tmp_path / "fim.wram", tmp_path / "r"
    r.write_text("400\n" + "4 START\n8\n6 A\n20\n40 UP\n16 LEFT\n4 A\n20\n" * 30 + f"wram {wram}\n")
    subprocess.run([pronto / "magitek", ROM, "--dados", tmp_path / "d", "--roteiro", r], check=True, capture_output=True, env=dict(os.environ, SDL_VIDEODRIVER="dummy"))
    pacote, = (tmp_path / "d").rglob("*.zip")
    repete = [sys.executable, "-I", RAIZ / "tools/bancada_replay.py", JOGO / "build/jogador.so", ROM]
    saida = json.loads(subprocess.run([*repete, pacote], check=True, capture_output=True, text=True).stdout)
    assert saida["trechos"][0]["wram_crc_final"] == "%08X" % zlib.crc32(wram.read_bytes())
    antigo = tmp_path / "antigo.zip"
    with zipfile.ZipFile(pacote) as de, zipfile.ZipFile(antigo, "w") as para:
        for n in de.namelist():
            para.writestr(n, de.read(n).replace(b"# motor: C\n", b""))
    p = subprocess.run([*repete, antigo], capture_output=True, text=True)
    assert p.returncode != 0 and "tempo do jogo original" in p.stderr


@pytest.mark.skipif(not ROM, reason="defina MAGITEK_TEST_ROM")
def test_viajante(pronto, tmp_path):
    """O jogador automatico comeca um jogo novo sozinho, passa da abertura e anda, sem queda nem tela presa."""
    subprocess.run(["make", "-C", JOGO, "-j4", "build/jogador.so"], check=True, capture_output=True, text=True)
    saida = tmp_path / "v.jsonl"
    subprocess.run([sys.executable, RAIZ / "tools/autoplay/viaja.py", JOGO / "build/jogador.so", ROM, saida, "--quadros", "12000", "novo"], check=True, capture_output=True, timeout=300)
    r = json.loads(saida.read_text())
    assert "caiu" not in r and not r["presas"] and len(r["mapas"]) >= 3 and len(r["eventos"]) > 20, r


@pytest.mark.skipif(not ROM, reason="defina MAGITEK_TEST_ROM")
def test_som_em_outro_nucleo(pronto):
    """A copia do som toca o mesmo que o jogo, e nao se cala quando ele para (jogo/espelho.c)."""
    r = subprocess.run([pronto / "confere_espelho", ROM, "60"], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr
