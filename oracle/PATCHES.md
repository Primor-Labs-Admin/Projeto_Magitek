# Alteracoes sobre o LakeSnes original (commit em UPSTREAM_COMMIT)

O codigo em `lakesnes/` e o do upstream (MIT, ver LICENSE-LakeSnes-MIT.txt), com **uma** alteracao:

1. `snes.c`, `free_accesstime()`: zera o ponteiro global `access_time` depois do `free`. No original, criar uma
   segunda instancia do emulador no mesmo processo (o que o host de testes faz a cada ramo da rota) escrevia em
   memoria liberada (heap-use-after-free, achado com AddressSanitizer). Nao muda o comportamento emulado.

Qualquer outra alteracao precisa entrar nesta lista, com o motivo, antes de ser usada em um teste diferencial.
