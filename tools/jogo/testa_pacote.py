"""Confere um pacote pronto, no Linux ou no Windows, sem a ROM do jogo: python3 testa_pacote.py PROGRAMA [PREFIXO...]

Usa a ROM inventada de rom_de_teste.py. Roda numa pasta com acentos e espacos e passa pelos pontos em que os dois sistemas
diferem: achar a ROM, abrir o video, ler mods, guardar e trocar arquivos, gravar a partida."""
import hashlib, json, os, shutil, subprocess, sys, tempfile, zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import rom_de_teste

prog = Path(sys.argv[1]).resolve()
t = Path(tempfile.mkdtemp(prefix="magitek ação é "))
casa = t / "João da Silva"
(casa / "Jogos").mkdir(parents=True)
rom = casa / "Jogos" / "cópia do cartucho.sfc"
rom.write_bytes(rom_de_teste.cria())
dados = t / "dados à parte"
amb = {**os.environ, "HOME": str(casa), "USERPROFILE": str(casa)}


def roda(roteiro, *a, video=None, casa_sem_rom=False):
    (t / "roteiro.txt").write_text(roteiro, encoding="utf-8")
    e = dict(amb)
    if video:
        e["SDL_VIDEODRIVER"] = video
    p = subprocess.run([str(prog), "--dados", str(dados), "--roteiro", str(t / "roteiro.txt"), *a],
                       env=e, cwd=t, capture_output=True, timeout=300)
    saida = (p.stdout + p.stderr).decode("utf-8", "replace")
    assert p.returncode == 0, (p.returncode, saida)
    return saida


# mod do jogador, em pacote: troca um byte vazio da ROM inventada
sha = hashlib.sha256(b"\0\0").hexdigest()
(dados / "mods").mkdir(parents=True)
with zipfile.ZipFile(dados / "mods" / "ação.magimod", "w", zipfile.ZIP_DEFLATED) as z:
    z.writestr("pacote.json", json.dumps({"formato": "magimod/1", "nome": "Teste", "mods": ["teste"]}))
    z.writestr("teste/mod.json", json.dumps({"id": "teste", "name": "Teste", "options": [{"id": "n", "name": "Não", "patches": []},
        {"id": "s", "name": "Sim", "patches": [{"addr": "D0:0000", "bytes": "01 02", "orig_sha256": sha}]}]}))

# acha a ROM sozinho, abre sem janela, joga, guarda o mesmo ponto duas vezes (a segunda troca o arquivo que ja existe)
ponto = "4 START\n40\n4 DOWN\n20\n4 A\n40\n4 A\n40\n4 A\n60\n"
saida = roda(f"60\npoe 1500 5c 00 00 c0\nfoto {t / 'jogo.bmp'}\n{ponto}{ponto}wram {t / 'ram.bin'}\n", "--mod", "teste=s", video="dummy")
assert (dados / "rom.txt").read_text(encoding="utf-8").strip().replace("\\", "/") == str(rom).replace("\\", "/")
ram = (t / "ram.bin").read_bytes()
assert len(ram) == 0x20000 and ram[0x1F00] >= 60, "a ROM de teste nao rodou"
assert (dados / "ff6.srm").read_bytes()[0] == 0x5A, "o save nao foi para o disco"
for n in ("ponto.state", "ponto.state.anterior", "ponto.ficha"):
    assert (dados / n).stat().st_size > 1000, n
assert not list(dados.glob("*.novo"))
g = list((dados / "gravacoes").iterdir())
assert len(g) == 1 and g[0].suffix == ".zip", g
with zipfile.ZipFile(g[0]) as z:
    assert z.testzip() is None
    texto = z.read("trecho-001.txt")
    assert b"\r" not in texto and b"# mods: teste=s" in texto, texto[:300]
assert "teste" not in saida, saida  # o mod nao foi recusado

# menu inicial com o video de verdade do sistema (janela escondida)
roda(f"inicio\n60\nfoto {t / 'inicio.bmp'}\n", "--inicio", str(rom))
b = (t / "inicio.bmp").read_bytes()
assert len(b) > 1280 * 720 * 3 and len(set(b[2000:-1:997])) > 40, "menu inicial vazio"
if len(sys.argv) > 2:
    shutil.copy(t / "inicio.bmp", sys.argv[2])
shutil.rmtree(t, ignore_errors=True)
print("pacote ok:", prog.name)
