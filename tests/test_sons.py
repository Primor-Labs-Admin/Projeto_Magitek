"""Musicas e efeitos do jogador no lugar dos do jogo (jogo/sons.c)."""
import array
import math
import os
import re
import shutil
import struct
import subprocess
import wave
from pathlib import Path

import pytest

RAIZ = Path(__file__).resolve().parents[1]
ROM = os.environ.get("MAGITEK_TEST_ROM")
TAXA = 48000


@pytest.fixture(scope="module")
def programa():
    if not ROM:
        pytest.skip("defina MAGITEK_TEST_ROM")
    if shutil.which("pkg-config") is None or subprocess.run(["pkg-config", "--exists", "sdl2"]).returncode:
        pytest.skip("precisa da SDL2")
    subprocess.run(["make", "-C", RAIZ / "jogo", "-j4", "all"], check=True, capture_output=True, text=True)
    return RAIZ / "jogo/build/magitek"


def apito(caminho, tom, segundos, taxa=44100):
    with wave.open(str(caminho), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(taxa)
        w.writeframes(b"".join(struct.pack("<h", int(16000 * math.sin(2 * math.pi * tom * i / taxa))) for i in range(int(segundos * taxa))))


def forca(amostras, tom):
    """Quanto ha de um tom, de 0 a 1 (um canal)."""
    n = len(amostras)
    a = sum(v * math.cos(2 * math.pi * tom * i / TAXA) for i, v in enumerate(amostras))
    b = sum(v * math.sin(2 * math.pi * tom * i / TAXA) for i, v in enumerate(amostras))
    return 2 * math.hypot(a, b) / n / 32768


def roda(programa, pasta, roteiro):
    (pasta / "r").write_text(roteiro)
    r = subprocess.run([programa, ROM, "--dados", pasta, "--sem-gravar", "--roteiro", pasta / "r"], capture_output=True, text=True, env=dict(os.environ, SDL_VIDEODRIVER="dummy"))
    assert r.returncode == 0, r.stdout + r.stderr
    return r.stdout


def esquerdo(arquivo, de, quadros):
    d = array.array("h", arquivo.read_bytes())[::2]
    return d[de * 800:(de + quadros) * 800]


def test_musica_trocada(programa, tmp_path):
    antes = roda(programa, tmp_path, f"900\ntoca\nouve 120 {tmp_path / 'original'}\nwram {tmp_path / 'w0'}\n")
    numero = re.search(r"Música ([0-9A-F]{2})", antes).group(1)
    assert "LEIA-ME.txt" in os.listdir(tmp_path / "sons")
    assert any(esquerdo(tmp_path / "original", 0, 120))
    # meio segundo de arquivo: so se ouve ate o fim porque a musica se repete
    apito(tmp_path / "sons" / f"Música-{numero.lower()} teste 50%.wav", 1000, 0.5)
    trocado = roda(programa, tmp_path, f"900\ntoca\nouve 120 {tmp_path / 'novo'}\nwram {tmp_path / 'w1'}\n")
    assert f"Música {numero} (sua)" in trocado
    som = esquerdo(tmp_path / "novo", 60, 3)
    tom = forca(som, 1000)
    assert tom > 0.02
    # quase nada alem do apito: a musica do jogo esta calada
    resto = math.sqrt(max(0, sum(v * v for v in som) / len(som) / 32768**2 - tom * tom / 2))
    assert resto < tom * 0.2
    # o jogo nao percebe a troca
    assert (tmp_path / "w0").read_bytes() == (tmp_path / "w1").read_bytes()


def test_arquivo_estragado_nao_atrapalha(programa, tmp_path):
    numero = re.search(r"Música ([0-9A-F]{2})", roda(programa, tmp_path, "900\ntoca\n")).group(1)
    for resto in (b"", b"OggS" + bytes(500), b"RIFF" + bytes(500), os.urandom(5000)):
        (tmp_path / "sons" / f"musica-{numero}.ogg").write_bytes(resto)
        saida = roda(programa, tmp_path, f"900\ntoca\nouve 60 {tmp_path / 'o'}\n")
        assert "(sua)" not in saida and any(esquerdo(tmp_path / "o", 0, 60))
