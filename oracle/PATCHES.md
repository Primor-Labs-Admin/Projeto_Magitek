# Alteracoes sobre o LakeSnes original (commit em UPSTREAM_COMMIT)

O codigo em `lakesnes/` e o do upstream (MIT, ver LICENSE-LakeSnes-MIT.txt), com **tres** alteracoes:

1. `snes.c`, `free_accesstime()`: zera o ponteiro global `access_time` depois do `free`. No original, criar uma
   segunda instancia do emulador no mesmo processo (o que o host de testes faz a cada ramo da rota) escrevia em
   memoria liberada (heap-use-after-free, achado com AddressSanitizer). Nao muda o comportamento emulado.

2. `snes.c`, `snes_handleState()`: ao carregar um estado, refaz a tabela `access_time` da area 80-FF. A tabela depende de
   `fastMem` ($420D), que vem do estado; no original ela ficava com o valor de antes da carga, e um estado com FastROM
   carregado num nucleo novo rodava em SlowROM e divergia (causa do achado de 2026-12-19 no README da Bancada). Nao muda
   nada em execucao sem carga de estado. Prova: `bancada/tests/core_test_nativo.py` com um estado de FastROM ligado.

3. `apu.c` e `apu.h`, `programa`: um gancho por instancia que ocupa o lugar do SPC700, para o programa de som em C
   (`native/src/magitek_spc.c`, ligado por `jogo/som_c.c`). Vazio de fabrica: sem ele nada muda.

Qualquer outra alteracao precisa entrar nesta lista, com o motivo, antes de ser usada em um teste diferencial.
