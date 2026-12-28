"""O passo dos quadros e a fila de som (jogo/ritmo.c), sem ROM, janela nem placa de som."""
import subprocess
from pathlib import Path

RAIZ = Path(__file__).resolve().parents[1]


def test_ritmo(tmp_path):
    t = tmp_path / "t"
    subprocess.run(["cc", "-g", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined", "-fno-sanitize-recover",
                    "-o", str(t), str(RAIZ / "tests/ritmo_teste.c"), str(RAIZ / "jogo/ritmo.c"), "-lm"], check=True)
    r = subprocess.run([str(t)], capture_output=True, text=True)
    assert r.returncode == 0 and r.stdout == "ok\n", r.stdout + r.stderr
