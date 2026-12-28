"""O jogo inteiro em C, da maquina ligada a conversa da neve, contra o que a ROM fez."""
import hashlib
import os
import subprocess
from pathlib import Path

import pytest

RAIZ = Path(__file__).resolve().parents[1]
ROM = os.environ.get("MAGITEK_TEST_ROM")

pytestmark = pytest.mark.skipif(not ROM, reason="defina MAGITEK_TEST_ROM")


@pytest.fixture(scope="module")
def jogo():
    subprocess.run(["make", "-C", RAIZ / "jogo", "-j4", "build/jogo_em_c"], check=True, capture_output=True)
    return RAIZ / "jogo/build/jogo_em_c"


# resumos do que a ROM deixou na memoria aos 4.600 quadros, com os mesmos botoes (gravados do original)
WRAM = {(0x1503, 0x1504): "c41371cc85ae6558", (0x1F64, 0x1F66): "1aed69ab097cc83d", (0x1600, 0x1863): "91c6c20620bb8605", (0x1869, 0x1A69): "ad65e3317066b5fb"}
SOM = {(0x200, 0x1C00): "f8b6a3f0ae0e0cd2", (0x1C00, 0x3400): "9098dc714dfb9203", (0x4800, 0xCD00): "d2cc7c0e61d5f6dd"}   # programa e tabelas; notas da musica; instrumentos (dali em diante e o eco)


def resumo(d): return hashlib.blake2b(d, digest_size=8).hexdigest()


def test_titulo_ate_a_neve(jogo, tmp_path):
    """Aperta A no titulo, passa a abertura e para na conversa da neve: mesmo mapa, fichas, itens, dinheiro e musica da ROM.

    Os quadros nao coincidem (o C carrega mais rapido), entao so se compara o que nao muda durante a cena."""
    (tmp_path / "roteiro.txt").write_text("".join(f"{q + d} {b:x}\n" for q in range(600, 4600, 24) for d, b in ((0, 0x80), (8, 0))))
    subprocess.run([jogo, ROM, "4600", tmp_path, "100000", tmp_path / "roteiro.txt"], check=True, timeout=120, stdout=subprocess.DEVNULL)
    for arquivo, trechos in (("wram.bin", WRAM), ("som.bin", SOM)):
        d = (tmp_path / arquivo).read_bytes()
        for (ini, fim), certo in trechos.items():
            assert resumo(d[ini:fim]) == certo, f"{arquivo} {ini:X}-{fim:X}"
