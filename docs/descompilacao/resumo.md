# Descompilacao: situacao das rotinas

Gerado por `tools/descomp/estado.py`; nao editar a mao. Cada celula: rotinas (bytes de instrucao).

| Banco | Conferidas | Parciais | Faltam |
|---|---|---|---|
| C0 campo | 513 (42748) | 1 (4) | 29 (2860) |
| C1 graficos de batalha | 686 (41489) | 4 (8980) | 95 (10727) |
| C2 batalha | 553 (32266) | 2 (408) | 59 (3878) |
| C3 menus | 1067 (41293) | 0 (0) | 319 (11477) |
| C5 som | 0 (0) | 1 (4) | 16 (1622) |
| D4 | 12 (882) | 0 (0) | 0 (0) |
| E5 | 0 (0) | 0 (0) | 15 (2512) |
| EE mapa-mundi | 0 (0) | 0 (0) | 274 (32395) |
| **Total** | 2831 (158678) | 8 (9396) | 807 (65471) |

conferida: ha versao em C igual a original em docs/descompilacao/conferidas.tsv, com
           todas as instrucoes exercitadas.
parcial:   algum codigo em native/ cita um endereco dentro da rotina; nao prova que ela esteja completa.
           Codigo antigo de campo, mapas, eventos e menus quase nao cita enderecos e aparece como falta.
falta:     nenhuma das duas.

A conferencia sorteia a memoria e compara com a rotina original no nucleo LakeSnes, sem video, som ou interrupcoes. Nao prova o jogo integrado.
`rotinas.tsv` traz enderecos, tamanhos e uso medidos pelo mapa da ROM (branch claude/autoplay-pc, commit e3703c1).
