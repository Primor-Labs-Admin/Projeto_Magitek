#!/bin/sh
# Monta o jogo em C do programa como biblioteca (nucleo.c) e a deixa onde o apd.py procura: $AP_NUCLEO, ou /tmp/fastcore.
set -e
R="$(cd "$(dirname "$0")/../.." && pwd)"
N="${AP_NUCLEO:-/tmp/fastcore}"; RUN="${AP_RUN:-/tmp/ap}"
mkdir -p "$N" "$RUN/ck"
make -s -C "$R/jogo" -j4 build/jogador.so
cp "$R/jogo/build/jogador.so" "$N/libfast.so"
echo "$N/libfast.so"
