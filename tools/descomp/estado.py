#!/usr/bin/env python3
"""Gera docs/descompilacao/estado.tsv e resumo.md: situacao de cada rotina original.

conferida: ha versao em C igual a original em docs/descompilacao/conferidas.tsv, com
           todas as instrucoes exercitadas.
parcial:   algum codigo em native/ cita um endereco dentro da rotina; nao prova que ela esteja completa.
           Codigo antigo de campo, mapas, eventos e menus quase nao cita enderecos e aparece como falta.
sem uso:   nenhum codigo do jogo chega a ela (enderecos e motivos em docs/descompilacao/inalcancaveis.tsv).
falta:     nenhuma das anteriores."""
import bisect, csv, re
from pathlib import Path

RAIZ = Path(__file__).resolve().parents[2]
DOC = RAIZ / "docs/descompilacao"


def tsv(nome):
    with open(DOC / nome) as f: return list(csv.DictReader(f, delimiter="\t"))


def main():
    rot = sorted(tsv("rotinas.tsv") + tsv("modulo.tsv"), key=lambda l: l["endereco"])
    inicio = [int(l["endereco"], 16) for l in rot]
    conf = {l["endereco"]: l for l in tsv("conferidas.tsv") if l["instrucoes"] == l["instrucoes_exercitadas"]}
    cit = {}
    for p in sorted([*RAIZ.glob("native/src/*.c"), *RAIZ.glob("native/include/*.h")]):
        if p.stem == "magitek_c2": continue
        for banco, off in re.findall(r"\b(C[0-35]|EE):([0-9A-Fa-f]{4})", p.read_text()):
            i = bisect.bisect_right(inicio, int(banco + off, 16)) - 1
            if i >= 0 and rot[i]["endereco"][:2] == banco: cit.setdefault(rot[i]["endereco"], set()).add(p.name)
    soma = {}
    mortos = {o for l in tsv("inalcancaveis.tsv") for o in range(int(l["inicio"], 16), int(l["fim"], 16))}
    with open(DOC / "estado.tsv", "w") as f:
        f.write("endereco\ttamanho_bytes\testado\tonde\n")
        for l in rot:
            e, b = l["endereco"], int(l["tamanho_bytes"])
            est = "conferida" if e in conf else "parcial" if e in cit else "sem uso" if {*range(int(e, 16), int(e, 16) + b)} <= mortos else "falta"
            onde = conf[e]["funcao_c"] if e in conf else ", ".join(sorted(cit.get(e, ())))
            f.write(f"{e}\t{b}\t{est}\t{onde}\n")
            for k in (e[:2], "total"):
                s = soma.setdefault(k, {}).setdefault(est, [0, 0]); s[0] += 1; s[1] += b
    nomes = {"C0": "C0 campo", "C1": "C1 graficos de batalha", "C2": "C2 batalha", "C3": "C3 menus", "C5": "C5 som",
             "D4": "D4", "E5": "E5", "EE": "EE mapa-mundi", "F0": "7E:5000 telas compactadas", "total": "**Total**"}
    with open(DOC / "resumo.md", "w") as f:
        f.write("# Descompilacao: situacao das rotinas\n\nGerado por `tools/descomp/estado.py`; nao editar a mao. "
                "Cada celula: rotinas (bytes de instrucao).\n\n| Banco | Conferidas | Parciais | Faltam | Sem uso |\n|---|---|---|---|---|\n")
        for k in [k for k in nomes if k in soma]:
            f.write(f"| {nomes[k]} | " + " | ".join("{} ({})".format(*soma[k].get(e, (0, 0))) for e in ("conferida", "parcial", "falta", "sem uso")) + " |\n")
        f.write("\n" + __doc__.split("\n\n", 1)[1].strip() + "\n\nA conferencia sorteia a memoria e compara com o que a rotina original "
                "fez (tests/gabaritos/rotinas.tsv), sem video, som ou interrupcoes. Nao prova o jogo integrado.\n"
                "`rotinas.tsv` traz enderecos, tamanhos e uso medidos pelo mapa da ROM (branch claude/autoplay-pc, commit e3703c1).\n"
                "`modulo.tsv` traz as rotinas do programa compactado em C2:686C: F0xxxx e o endereco 7E:xxxx depois de aberto.\n")
    print(open(DOC / "resumo.md").read())


if __name__ == "__main__": main()
