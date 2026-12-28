# Descompilacao: situacao das rotinas

Gerado por `tools/descomp/estado.py`; nao editar a mao. Cada celula: rotinas (bytes de instrucao).

| Banco | Conferidas | Parciais | Faltam | Sem uso |
|---|---|---|---|---|
| C0 campo | 516 (42758) | 0 (0) | 27 (2854) | 0 (0) |
| C1 graficos de batalha | 784 (61183) | 0 (0) | 0 (0) | 1 (13) |
| C2 batalha | 604 (36457) | 0 (0) | 8 (40) | 2 (55) |
| C3 menus | 1067 (41293) | 0 (0) | 319 (11477) | 0 (0) |
| C5 som | 0 (0) | 1 (4) | 16 (1622) | 0 (0) |
| D4 | 12 (882) | 0 (0) | 0 (0) | 0 (0) |
| E5 | 0 (0) | 0 (0) | 15 (2512) | 0 (0) |
| EE mapa-mundi | 271 (32229) | 0 (0) | 1 (12) | 2 (154) |
| **Total** | 3254 (214802) | 1 (4) | 386 (18517) | 5 (222) |

conferida: ha versao em C igual a original em docs/descompilacao/conferidas.tsv, com
           todas as instrucoes exercitadas.
parcial:   algum codigo em native/ cita um endereco dentro da rotina; nao prova que ela esteja completa.
           Codigo antigo de campo, mapas, eventos e menus quase nao cita enderecos e aparece como falta.
sem uso:   nenhum codigo do jogo chega a ela (enderecos e motivos em docs/descompilacao/inalcancaveis.tsv).
falta:     nenhuma das anteriores.

A conferencia sorteia a memoria e compara com a rotina original no nucleo LakeSnes, sem video, som ou interrupcoes. Nao prova o jogo integrado.
`rotinas.tsv` traz enderecos, tamanhos e uso medidos pelo mapa da ROM (branch claude/autoplay-pc, commit e3703c1).
