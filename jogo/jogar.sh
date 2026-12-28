#!/bin/sh
# Abre o jogo. Se o programa pronto nao rodar neste Linux, compila na hora.
aqui=$(dirname "$(readlink -f "$0")")
prog="$aqui/build/magitek"
if [ ! -x "$prog" ] || ldd "$prog" 2>&1 | grep -q "not found"; then
  if ! { command -v make && command -v cc && pkg-config --exists sdl2 zlib; } >/dev/null 2>&1; then
    echo "Faltam ferramentas. No CachyOS/Arch, rode:  sudo pacman -S --needed base-devel sdl2-compat zlib"
    echo "No Ubuntu/Debian:  sudo apt install build-essential pkg-config libsdl2-dev zlib1g-dev"
    echo "Depois abra este script de novo."
    exit 1
  fi
  echo "Compilando para este computador..."
  make -C "$aqui" clean >/dev/null && make -C "$aqui" -j4 >/dev/null || exit 1
fi
exec "$prog" "$@"
