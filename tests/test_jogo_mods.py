"""Motor de mods do jogo (jogo/mods.c), com uma ROM inventada."""
import hashlib, json, random, subprocess, zipfile
from pathlib import Path
import pytest

RAIZ = Path(__file__).resolve().parents[1]
ROM = random.Random(6).randbytes(3145728)


@pytest.fixture(scope="module")
def prog(tmp_path_factory):
    d = tmp_path_factory.mktemp("mods")
    (d / "rom").write_bytes(ROM)
    subprocess.run(["cc", "-g", "-Wall", "-Wextra", "-Wno-format-truncation", "-Werror", "-fsanitize=address,undefined", "-fno-sanitize-recover",
                    "-o", str(d / "t"), str(RAIZ / "tests/mods_teste.c"), str(RAIZ / "jogo/mods.c"), "-lz"], check=True)
    return lambda pasta, *a: subprocess.run([str(d / "t"), str(d / "rom"), str(pasta), *a], check=True, capture_output=True, text=True).stdout.splitlines()


def mod(i, onde=0x1000, novos=b"\x01\x02", **k):
    sha = hashlib.sha256(ROM[onde:onde + len(novos)]).hexdigest()
    addr = "%02X:%04X" % (0xC0 + (onde >> 16), onde & 0xFFFF)
    return {"id": i, "name": i, "options": [{"id": "n", "name": "Não", "patches": []},
            {"id": "s", "name": "Sim", "patches": [{"addr": addr, "bytes": novos.hex(" "), "orig_sha256": sha}]}], **k}


def pacote(c, mods, formato="magimod/1", extra=(), modo=zipfile.ZIP_DEFLATED):
    with zipfile.ZipFile(c, "w", modo) as z:
        z.writestr("pacote.json", json.dumps({"formato": formato, "nome": "P", "mods": [m["id"] for m in mods]}))
        for m in mods:
            z.writestr(m["id"] + "/mod.json", json.dumps(m))
        for n in extra:
            z.writestr(n, "x")


@pytest.mark.parametrize("modo", [zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED])
def test_troca_so_quando_ligado(prog, tmp_path, modo):
    pacote(tmp_path / "a.magimod", [mod("a")], modo=modo)
    assert prog(tmp_path) == ["ligados "]
    assert prog(tmp_path, "a=1") == ["muda 1 ", "ligados a=s", "byte 001000 01", "byte 001001 02"]


def test_relacoes(prog, tmp_path):
    pacote(tmp_path / "a.magimod", [mod("a"), mod("b", 0x2000, requer=["a"]), mod("c", 0x3000, conflita=["a"]), mod("d", 0x4000, requer=["falta"]),
                                    mod("e", 0x5000, requer=["a", "c"])])
    r = prog(tmp_path, "b=1", "c=1", "d=1", "e=1")
    assert r[0] == "muda 1 a ligado junto: b precisa dele. "
    assert r[1] == "muda 1 a desligado: conflita com c. b desligado: precisa de a. "
    assert r[2].startswith("muda 0 d precisa do mod") and r[3].startswith("muda 0 e precisa de mods que conflitam")
    assert r[4] == "ligados c=s"


def test_dois_no_mesmo_byte(prog, tmp_path):
    pacote(tmp_path / "a.magimod", [mod("a"), mod("b", 0x1001, b"\x09\x0a")])
    r = prog(tmp_path, "a=1", "b=1")
    assert "byte 001002 0a" not in r and r[-1] == "fora b: mexe no mesmo lugar do jogo que a"


def test_recusas(prog, tmp_path):
    outra = mod("a"); outra["options"][1]["patches"][0]["orig_sha256"] = "0" * 64
    ligada = mod("a"); ligada["options"].reverse()
    casos = {"outra ROM": ([outra], {}), "primeira opção": ([ligada], {}), "só repete": ([mod("a", novos=ROM[0x1000:0x1002])], {}),
             "fora da ROM": ([mod("a", 0x300000 - 1)], {}), "Rainbow Shell": ([mod("a")], {"formato": "trsmod/1"}),
             "caminho perigoso": ([mod("a")], {"extra": ["../x.txt"]}), "só pode ter": ([mod("a")], {"extra": ["a/x.sfc"]}),
             "fora das pastas": ([mod("a")], {"extra": ["b/x.txt"]}), "lista de mods": ([mod("A b")], {})}
    for n, (motivo, (mods, k)) in enumerate(casos.items()):
        d = tmp_path / str(n); d.mkdir()
        pacote(d / "x.magimod", mods, **k)
        r = prog(d)
        assert len(r) == 2 and motivo in r[0] and r[0].startswith("recusado x.magimod"), (motivo, r)


def test_pacotes_estragados_nao_derrubam(prog, tmp_path):
    pacote(tmp_path / "bom", [mod("a"), mod("b", 0x2000, requer=["a"])])
    bom, sorte = (tmp_path / "bom").read_bytes(), random.Random(1)
    for i in range(300):
        b = bytearray(bom)
        for _ in range(sorte.randint(1, 6)):
            b[sorte.randrange(len(b))] = sorte.randrange(256)
        (tmp_path / ("%03d.magimod" % i)).write_bytes(b[:sorte.randrange(len(b))] if i % 9 == 0 else b)
    prog(tmp_path)


def test_letras_de_um_mod_de_idioma(prog, tmp_path):
    m = mod("a")
    m["options"][1]["interface"] = {"letras": {"C9": "ã"}, "letras_falas": {"69": "ã", "6a": "漢"}}
    pacote(tmp_path / "a.magimod", [m])
    assert prog(tmp_path) == ["ligados "]
    assert prog(tmp_path, "a=1")[-3:] == ["letra 0 c9 ã", "letra 1 69 ã", "letra 1 6a 漢"]


@pytest.mark.parametrize("ruim", [{"letras": {"C9": "ab"}}, {"letras": {"9": "a"}}, {"letras": {"C9": ""}}, {"letras": {"C9": 1}}, {"letras": ["a"]}, {},
                                  {"letras": {"C9": "a"}, "vidro": "azul"}])
def test_letras_recusadas(prog, tmp_path, ruim):
    m = mod("a")
    m["options"][1]["interface"] = ruim
    pacote(tmp_path / "a.magimod", [m])
    assert prog(tmp_path)[0].startswith("recusado")
