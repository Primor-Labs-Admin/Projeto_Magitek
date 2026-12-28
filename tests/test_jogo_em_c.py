"""O jogo inteiro em C (mg_game) sobre o video e o som do LakeSnes, sem o 65816."""
import os
import subprocess
from pathlib import Path

import pytest

RAIZ = Path(__file__).resolve().parents[1]
ROM = os.environ.get("MAGITEK_TEST_ROM")
MODULOS = [f"magitek_{m}.c" for m in ("c5", "e5", "7e", "d4", "game", "hw", "mods", "spc")]

pytestmark = pytest.mark.skipif(not ROM, reason="defina MAGITEK_TEST_ROM")


@pytest.fixture(scope="module")
def jogo(tmp_path_factory):
    destino = tmp_path_factory.mktemp("jogo") / "jogo_em_c"
    fontes = [RAIZ / "tools/descomp/jogo_em_c.c", RAIZ / "jogo/som_c.c", *sorted((RAIZ / "oracle/lakesnes").glob("*.c"))]
    for banco in ("c0", "c1", "c2", "c3", "ee"):
        fontes += sorted((RAIZ / "native/src").glob(f"magitek_{banco}*.c"))
    fontes += [RAIZ / "native/src" / m for m in MODULOS]
    subprocess.run(["cc", "-O1", "-w", "-I", RAIZ / "oracle/lakesnes", "-I", RAIZ / "native/include", "-I", RAIZ / "jogo", *fontes, "-lm", "-o", destino], check=True)
    return destino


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
