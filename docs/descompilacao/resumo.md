# Descompilacao: situacao das rotinas

Gerado por `tools/descomp/estado.py`; nao editar a mao. Cada celula: rotinas (bytes de instrucao).

| Banco | Conferidas | Parciais | Faltam |
|---|---|---|---|
| C0 campo | 270 (12640) | 1 (4) | 272 (32968) |
| C1 graficos de batalha | 0 (0) | 5 (4257) | 780 (56939) |
| C2 batalha | 444 (23034) | 2 (408) | 168 (13110) |
| C3 menus | 1063 (41281) | 0 (0) | 323 (11489) |
| C5 som | 0 (0) | 1 (4) | 16 (1622) |
| D4 | 12 (882) | 0 (0) | 0 (0) |
| E5 | 0 (0) | 0 (0) | 15 (2512) |
| EE mapa-mundi | 0 (0) | 0 (0) | 274 (32395) |
| **Total** | 1789 (77837) | 9 (4673) | 1848 (151035) |

conferida: ha versao em C igual a original em docs/descompilacao/conferidas.tsv, com
           todas as instrucoes exercitadas.
parcial:   algum codigo em native/ cita um endereco dentro da rotina; nao prova que ela esteja completa.
           Codigo antigo de campo, mapas, eventos e menus quase nao cita enderecos e aparece como falta.
falta:     nenhuma das duas.

A conferencia sorteia a memoria e compara com a rotina original no nucleo LakeSnes, sem video, som ou interrupcoes. Nao prova o jogo integrado.
`rotinas.tsv` traz enderecos, tamanhos e uso medidos pelo mapa da ROM (branch claude/autoplay-pc, commit e3703c1).
