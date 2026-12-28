#!/usr/bin/env python3
"""Monta jogo/mods/evolucao_espers/mod.json: as arvores deste arquivo mais o codigo de evolucao_espers.s.

    python3 tools/mods/evolucao_espers.py --rom ROM.sfc            escreve o mod.json (precisa de ca65 e ld65, do pacote cc65)
    python3 tools/mods/evolucao_espers.py --rom ROM.sfc --confere  so confere se o mod.json esta em dia

Para mexer no equilibrio, mude DEGRAUS, CRESCIMENTO ou ARVORES e rode de novo. O jogo mostra os textos a partir destes dados."""
import argparse, json, subprocess, sys, tempfile
from pathlib import Path

AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI.parent))
import magimod

MOD = AQUI.parents[1] / "jogo/mods/evolucao_espers"

# pontos de magia para chegar a cada nivel; 100 e o fim
DEGRAUS = [0, 10, 30, 60, 100]

# dezesseis avos de ponto por nivel: vigor, velocidade, resistencia, magia (8 = um ponto a cada dois niveis)
CRESCIMENTO = {
    "Terra": (2, 5, 2, 8), "Locke": (5, 8, 2, 2), "Cyan": (8, 2, 5, 2), "Shadow": (8, 5, 2, 2), "Edgar": (8, 2, 5, 2),
    "Sabin": (8, 2, 5, 2), "Celes": (5, 2, 2, 8), "Strago": (2, 2, 5, 8), "Relm": (2, 5, 2, 8), "Setzer": (5, 8, 2, 2),
    "Mog": (5, 2, 8, 2), "Gau": (8, 5, 2, 2), "Gogo": (6, 6, 6, 6), "Umaro": (10, 4, 6, 1)}

# efeitos: (tipo, valor). $40 + lugar soma em $11A0 + lugar; $80 + lugar liga bits; $C1 golpe, $C2 cura (oitavos); $C3 elemento (+1/4)
magia, resistencia, velocidade, vigor = ((lambda v, t=t: (t, v)) for t in (0x40, 0x42, 0x44, 0x46))
golpe, cura = ((lambda v, t=t: (t, v)) for t in (0xC1, 0xC2))
PV_OITAVO, PM_OITAVO, PM_QUARTO = (0xB5, 0x10), (0xB5, 0x80), (0xB5, 0x20)
RAIO = 4
MAIS_RAIO, MEIO_RAIO, ABSORVE_RAIO = (0xC3, RAIO), (0x99, RAIO), (0x96, RAIO)
SEM_VENENO, SEM_SILENCIO_SONO, SEM_CONFUSAO_FURIA = (0xB2, 0x06), (0xB3, 0x88), (0xB3, 0x30)  # veneno e zumbi
REGEN, MEIO_PM, CONTRA_ATAQUE, PROTEGE = (0xB4, 0x02), (0xB7, 0x20), (0xB8, 0x02), (0xB8, 0x40)

# numero do esper: nivel 1; duas casas para os niveis 2, 3 e 4; Mestre
ARVORES = {
    0: [[magia(6)], [magia(2)], [vigor(4)], [MAIS_RAIO], [MEIO_RAIO], [magia(2)], [PM_OITAVO], [ABSORVE_RAIO]],                          # Ramuh
    17: [[magia(3), resistencia(6)], [cura(2)], [PM_OITAVO], [PV_OITAVO], [SEM_VENENO], [magia(4)], [resistencia(6)], [REGEN]],          # Kirin
    3: [[velocidade(6)], [magia(3)], [velocidade(3)], [SEM_SILENCIO_SONO], [SEM_CONFUSAO_FURIA], [magia(4)], [PM_QUARTO], [MEIO_PM]],    # Siren
    8: [[golpe(1)], [vigor(6)], [velocidade(6)], [golpe(1)], [PV_OITAVO], [vigor(6)], [PROTEGE], [CONTRA_ATAQUE]],                       # Stray
}

CODIGO, DADOS, PONTE = 0x3F091, 0x3F800, 0x2FAF0


def dados():
    linhas = ["DEGRAUS: .byte " + ",".join(map(str, DEGRAUS))]
    linhas.append("CRESCIMENTO: .byte " + ",".join(str(v) for c in CRESCIMENTO.values() for v in c))
    ordem = sorted(ARVORES)
    linhas.append("INDICE: .byte " + ",".join(str(ordem.index(e)) if e in ARVORES else "$FF" for e in range(27)))
    linhas.append("ARVORES:")
    for e in ordem:
        casas = ARVORES[e]
        assert len(casas) == 8 and all(1 <= len(c) <= 2 for c in casas)
        linhas += ["  .byte " + ",".join(str(b) for ef in (c + [(0, 0)])[:2] for b in ef) for c in casas]
    return "\n".join(linhas) + "\n"


def monta():
    with tempfile.TemporaryDirectory() as t:
        t = Path(t)
        (t / "dados.inc").write_text(dados())
        (t / "cfg").write_text(
            "MEMORY { A: start=$C3F091, size=$76F, file=\"a\"; B: start=$C3F800, size=$7F0, file=\"b\"; C: start=$C2FAF0, size=$40, file=\"c\"; }\n"
            "SEGMENTS { CODIGO: load=A, type=ro; DADOS: load=B, type=ro; PONTE: load=C, type=ro; }\n")
        subprocess.run(["ca65", "-I", str(t), "-o", str(t / "o"), str(AQUI / "evolucao_espers.s")], check=True)
        subprocess.run(["ld65", "-C", "cfg", "-Ln", "nomes", "-o", "x", "o"], check=True, cwd=t)
        nomes = {p[2].lstrip("."): int(p[1], 16) for p in (l.split() for l in (t / "nomes").read_text().splitlines())}
        return [(t / a).read_bytes() for a in "abc"], nomes


def trocas():
    (codigo, tabela, ponte), n = monta()
    jsl = lambda nome: b"\x22" + n[nome].to_bytes(3, "little")
    jsr = lambda nome: b"\x20" + (n[nome] & 0xFFFF).to_bytes(2, "little")
    lista = [(CODIGO, codigo), (DADOS, tabela), (PONTE, ponte),
             (0x20EDE, jsl("ficha") + b"\xea"),        # fim da copia dos atributos, no calculo da ficha
             (0x25E6F, jsr("ponte_ponto")),            # vitoria: aprendizado pelo esper
             (0x2322E, jsr("ponte_golpe")),  # dano: reliquias do atacante
             (0x32930, jsr("equipa") + b"\xea\xea"),   # menu: por ou tirar um esper
             (0x358CE, jsr("casa")),                   # menu: tela do esper
             (0x0BB1F, b"\x40")]                       # jogo novo: zera tambem a marca e as escolhas
    t = [{"addr": "%02X:%04X" % (0xC0 + (o >> 16), o & 0xFFFF), "bytes": b.hex(" ").upper()} for o, b in lista]
    t.append({"addr": "D8:6E0A", "bytes": " ".join(["FF"] * 27), "passo": 11})  # sem o bonus antigo ao subir de nivel
    return t


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("--rom", required=True)
    p.add_argument("--confere", action="store_true")
    a = p.parse_args()
    rom = magimod.le_rom(a.rom)
    m = {"id": "evolucao_espers", "name": "Evolução dos espers",
         "description": "Protótipo. Cada pessoa cresce um pouco por nível, com ou sem esper. O esper ganha pontos nas lutas, vai do nível 1 ao Mestre e "
                        "abre casas de uma árvore, que valem enquanto ele está equipado. Por enquanto só Ramuh, Kirin, Siren e Stray têm árvore; "
                        "os outros só ensinam magias. O bônus antigo ao subir de nível sai. Desligar o mod traz os atributos de antes.",
         "options": [{"id": "nao", "name": "Não", "patches": []}, {"id": "sim", "name": "Sim", "patches": trocas()}]}
    for t in m["options"][1]["patches"]:
        pos, novos = magimod.coberto(t, rom)
        t["orig_sha256"] = magimod.hashlib.sha256(bytes(rom[p] for p in pos)).hexdigest()
        if t["addr"] in ("C3:F091", "C3:F800", "C2:FAF0") and set(rom[p] for p in pos) != {255}:
            sys.exit("%s não está livre" % t["addr"])
    s = json.dumps(m, ensure_ascii=False, indent=1) + "\n"
    alvo = MOD / "mod.json"
    if a.confere:
        sys.exit(0 if alvo.exists() and alvo.read_text(encoding="utf-8") == s else "mod.json não corresponde à fonte: rode sem --confere")
    MOD.mkdir(exist_ok=True)
    alvo.write_text(s, encoding="utf-8")
    print("escrito", alvo)


if __name__ == "__main__":
    main()
