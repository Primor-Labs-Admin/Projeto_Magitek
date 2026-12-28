# Descompilacao: situacao das rotinas

Gerado por `tools/descomp/estado.py`; nao editar a mao. Cada celula: rotinas (bytes de instrucao).

| Banco | Conferidas | Parciais | Faltam | Sem uso |
|---|---|---|---|---|
| C0 campo | 530 (44936) | 0 (0) | 0 (0) | 13 (676) |
| C1 graficos de batalha | 784 (61183) | 0 (0) | 0 (0) | 1 (13) |
| C2 batalha | 612 (36497) | 0 (0) | 0 (0) | 2 (55) |
| C3 menus | 1383 (52737) | 0 (0) | 0 (0) | 3 (33) |
| C5 som | 15 (1618) | 0 (0) | 0 (0) | 2 (8) |
| D4 | 12 (882) | 0 (0) | 0 (0) | 0 (0) |
| E5 | 14 (2511) | 0 (0) | 0 (0) | 1 (1) |
| EE mapa-mundi | 272 (32241) | 0 (0) | 0 (0) | 2 (154) |
| 7E:5000 telas compactadas | 180 (7310) | 0 (0) | 0 (0) | 1 (1) |
| **Total** | 3802 (239915) | 0 (0) | 0 (0) | 25 (941) |

conferida: ha versao em C igual a original em docs/descompilacao/conferidas.tsv, com
           todas as instrucoes exercitadas.
parcial:   algum codigo em native/ cita um endereco dentro da rotina; nao prova que ela esteja completa.
           Codigo antigo de campo, mapas, eventos e menus quase nao cita enderecos e aparece como falta.
sem uso:   nenhum codigo do jogo chega a ela (enderecos e motivos em docs/descompilacao/inalcancaveis.tsv).
falta:     nenhuma das anteriores.

A conferencia sorteia a memoria e compara com o que a rotina original fez (tests/gabaritos/rotinas.tsv), sem video, som ou interrupcoes. Nao prova o jogo integrado.
`rotinas.tsv` traz enderecos, tamanhos e uso medidos pelo mapa da ROM (branch claude/autoplay-pc, commit e3703c1).
`modulo.tsv` traz as rotinas do programa compactado em C2:686C: F0xxxx e o endereco 7E:xxxx depois de aberto.
