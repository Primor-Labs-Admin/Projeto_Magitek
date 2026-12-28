"""O jogo inteiro em C, da maquina ligada a conversa da neve, contra a ROM no emulador."""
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


def joga(jogo, pasta, quem, quadros, roteiro):
    pasta = pasta / quem
    pasta.mkdir()
    (pasta / "roteiro.txt").write_text("".join(f"{q} {b:x}\n" for q, b in roteiro))
    subprocess.run([jogo, ROM, quem, str(quadros), pasta, "100000", pasta / "roteiro.txt"], check=True, timeout=120, stdout=subprocess.DEVNULL)
    return (pasta / "wram.bin").read_bytes(), (pasta / "som.bin").read_bytes()


def test_titulo_ate_a_neve(jogo, tmp_path):
    """Aperta A no titulo, passa a abertura e para na conversa da neve: mesmo mapa, fichas, itens e dinheiro da ROM no nucleo completo.

    Os quadros nao coincidem (o C carrega mais rapido), entao so se compara o que nao muda durante a cena."""
    aperta = [(q + d, b) for q in range(600, 4600, 24) for d, b in ((0, 0x80), (8, 0))]
    (c, som_c), (original, som) = (joga(jogo, tmp_path, quem, 4600, aperta) for quem in ("c", "original"))
    assert c[0x1503] == original[0x1503] == 0xC0                # a interrupcao de video e a do campo
    assert c[0x1F64:0x1F66] == original[0x1F64:0x1F66]
    assert c[0x1600:0x1863] == original[0x1600:0x1863]
    assert c[0x1869:0x1A69] == original[0x1869:0x1A69]
    assert som_c[0x200:0x1C00] == som[0x200:0x1C00]            # programa e tabelas no processador de som
    assert som_c[0x1C00:0x3400] == som[0x1C00:0x3400]          # notas da musica
    assert som_c[0x4800:0xCD00] == som[0x4800:0xCD00]          # instrumentos; dali em diante e o eco
