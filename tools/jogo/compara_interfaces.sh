#!/bin/sh
# compara_interfaces.sh ESTADO ROTEIRO
# Roda o mesmo roteiro com a interface moderna e com a original e compara a memoria do jogo no fim.
# So vale para roteiros de batalha, de campo e de loja: no menu, a interface moderna aperta outros botoes.
# ROM em MAGITEK_TEST_ROM; compile antes com make -C jogo.
set -eu
raiz=$(cd "$(dirname "$0")/../.." && pwd)
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
for m in moderna original; do
  grep -v -E '^(foto|wram|texto|mede)' "$2" > "$t/$m.txt"
  echo "wram $t/$m.bin" >> "$t/$m.txt"
  op=; [ $m = original ] && op=--menu-original
  SDL_VIDEODRIVER=dummy "$raiz/jogo/build/magitek" "$MAGITEK_TEST_ROM" --dados "$t/$m" --sem-gravar --estado "$1" --roteiro "$t/$m.txt" $op > /dev/null
done
cmp "$t/moderna.bin" "$t/original.bin" && echo "memoria igual"
