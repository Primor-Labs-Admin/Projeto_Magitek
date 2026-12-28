#!/bin/sh
# confere_larga.sh ESTADO...
# Para cada estado guardado: 1) a tela larga refaz tambem as 240 colunas do meio, e elas tem de sair como as da imagem original;
# 2) a memoria do jogo, depois de andar um pouco, tem de ser a mesma com a tela larga ligada e desligada.
# ROM em MAGITEK_TEST_ROM; compile antes com make -C jogo.
set -eu
raiz=$(cd "$(dirname "$0")/../.." && pwd)
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
anda='40 LEFT\n20\n60 RIGHT\n20\n50 UP\n30\n60 DOWN\n30\n8 A\n60\n'
erros=0
for e in "$@"; do
  for l in 0 1; do
    { echo "larga $l"; [ $l = 0 ] || echo confere; [ $l = 1 ] || echo 60; printf "$anda"; echo "wram $t/$l.bin"; } > "$t/$l.txt"
    SDL_VIDEODRIVER=dummy "$raiz/jogo/build/magitek" "$MAGITEK_TEST_ROM" --dados "$t/$l" --sem-gravar --estado "$e" --tamanho 1720x720 --roteiro "$t/$l.txt" > "$t/$l.out"
  done
  m=diferente; cmp -s "$t/0.bin" "$t/1.bin" && m=igual
  c=$(sed -n 's/^tela larga: //p' "$t/1.out")
  echo "$e: $c; memoria $m"
  case "$c" in *" 0 diferentes") ;; *) erros=1 ;; esac
  [ $m = igual ] || erros=1
done
exit $erros
