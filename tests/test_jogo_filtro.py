"""Filtros de imagem do jogo (jogo/filtro.c), sem ROM nem janela."""
import subprocess
from pathlib import Path

RAIZ = Path(__file__).resolve().parents[1]


def test_filtros(tmp_path):
    t = tmp_path / "t"
    subprocess.run(["cc", "-g", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined", "-fno-sanitize-recover",
                    "-o", str(t), str(RAIZ / "tests/filtro_teste.c"), str(RAIZ / "jogo/filtro.c")], check=True)
    assert subprocess.run([str(t)], check=True, capture_output=True, text=True).stdout == "ok\n"
