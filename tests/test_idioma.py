"""tools/idioma.py: monta uma traducao pequena, escrita aqui, sobre a ROM de quem testa."""
import json, os, subprocess, sys
from pathlib import Path
import pytest

RAIZ = Path(__file__).resolve().parents[1]
ROM = os.environ.get("MAGITEK_TEST_ROM")
pytestmark = pytest.mark.skipif(not ROM, reason="precisa de MAGITEK_TEST_ROM")
CONF = {"id": "idioma", "nome": "Idioma", "descricao": "Teste.", "opcao": "teste", "nome_opcao": "Teste"}


def monta(tmp_path, texto):
    d = tmp_path / "textos"
    d.mkdir()
    (d / "idioma.json").write_text(json.dumps(CONF), encoding="utf-8")
    (d / "a.txt").write_text(texto, encoding="utf-8")
    r = subprocess.run([sys.executable, "-I", RAIZ / "tools/idioma.py", "montar", d, "--rom", ROM, "-o", tmp_path / "mod", "--rom-pronta", tmp_path / "rom"], capture_output=True, text=True)
    return r


def le_fala(rom, i):
    """Le como o jogo le: ponteiro, banco pelo primeiro numero do banco CE, pares."""
    p16 = lambda a: rom[a] | rom[a + 1] << 8
    a = (0xE0000 if i >= p16(0xCE600) else 0xD0000) + p16(0xCE602 + 2 * i)
    o = []
    while rom[a]:
        o += rom[0xDFA0 + 2 * (rom[a] - 128):][:2] if rom[a] >= 128 else [rom[a]]
        a += 1
    return o


def test_troca_e_confere(tmp_path):
    r = monta(tmp_path, "[falas]\n20 Ação à toa.\n3083 Até já!\n[itens]\n0 Pão\n[ataques]\n50 Raio Bom\n[lugares]\n1 Cidade\n[menus]\n337DB Equipamento\n")
    assert r.returncode == 0, r.stdout + r.stderr
    rom, limpa = (tmp_path / "rom").read_bytes(), Path(ROM).read_bytes()[-3145728:]
    assert rom[0x12B300] == limpa[0x12B300] and rom[0x12B301:0x12B30D] == bytes([0x8F, 0xC9, 0xA8]) + b"\xff" * 9
    assert rom[0x26F7B9 + 500:0x26F7B9 + 510] == bytes([0x91, 0x9A, 0xA2, 0xA8, 0xFE, 0x81, 0xA8, 0xA6, 0xFF, 0xFF])     # FF no meio cortaria o nome no aviso da luta
    assert le_fala(rom, 20) == [0x20, 0x68, 0x69, 0x48, 0x7F, 0x7E, 0x7F, 0x4D, 0x48, 0x3A, 0x65]
    assert le_fala(rom, 3083)[:7] == [0x20, 0x4D, 0x71, 0x7F, 0x43, 0x70, 0x5E]
    assert le_fala(rom, 100) == le_fala(limpa, 100)
    p = rom[0x33759] | rom[0x3375A] << 8                     # nao cabe onde estava: a lista aponta para o lugar novo
    assert 0xFC00 <= p < 0xFFB0 and rom[0x30000 + p + 2:0x30000 + p + 14] == bytes([0x84, 0xAA, 0xAE, 0xA2, 0xA9, 0x9A, 0xA6, 0x9E, 0xA7, 0xAD, 0xA8, 0])
    subprocess.run([sys.executable, "-I", RAIZ / "tools/magimod.py", "empacotar", tmp_path / "mod/idioma", "-o", tmp_path / "p.magimod"], check=True)
    assert "PACOTE OK" in subprocess.run([sys.executable, "-I", RAIZ / "tools/magimod.py", "conferir", tmp_path / "p.magimod", "--rom", ROM], check=True, capture_output=True, text=True).stdout
    letras = json.loads((tmp_path / "mod/idioma/mod.json").read_text(encoding="utf-8"))["options"][1]["interface"]
    assert letras["letras"]["C9"] == "ã" and letras["letras_falas"]["69"] == "ã"


@pytest.mark.parametrize("texto,erro", [("[itens]\n0 Um nome comprido demais\n", "passa de"), ("[falas]\n20 漢\n", "letra que não existe"),
                                        ("[menus]\n31A7F Começar tudo de novo\n", "só cabem"), ("[nada]\n1 a\n", "seção desconhecida")])
def test_erros(tmp_path, texto, erro):
    r = monta(tmp_path, texto)
    assert r.returncode and erro in r.stdout
