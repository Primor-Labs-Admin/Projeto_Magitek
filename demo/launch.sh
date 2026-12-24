#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
if [ "$#" -lt 1 ]; then echo "Uso: $0 /caminho/FF3-USA-1.0.zip [--smoke DIRETORIO]" >&2; exit 2; fi
if [ "${MAGITEK_REBUILD:-0}" = 1 ]; then make -C "$root/native" clean; fi
if [ ! -f "$root/native/build/libmagitek.so" ]; then make -C "$root/native"; fi
exec python3 "$root/demo/first_playable_r02.py" "$@"
