#!/bin/sh
# Cria uma COPIA do LakeSnes com um gancho de leitura do CPU (g_rd_hook) em DESTINO. Nao altera oracle/lakesnes.
# Uso: make_hooked_lakesnes.sh DESTINO ; depois: cc -O2 -std=gnu99 -w -IDESTINO tools/ai_read_trace.c DESTINO/*.c -lm -o ai_read_trace
set -e; D="$1"; [ -n "$D" ] || { echo "uso: $0 DESTINO"; exit 2; }
mkdir -p "$D"; cp "$(dirname "$0")"/../oracle/lakesnes/*.c "$(dirname "$0")"/../oracle/lakesnes/*.h "$D"/
python3 - "$D/snes.c" <<'PY'
import sys
p=sys.argv[1]; s=open(p).read()
a="uint8_t snes_cpuRead(void* mem, uint32_t adr) {"
b="  uint8_t rv = snes_read(snes, adr);\n  snes_runCycles(snes, 4);\n  return rv;"
assert s.count(a)==1 and s.count(b)==1
s=s.replace(a,"void (*g_rd_hook)(uint32_t,uint8_t)=0;\n"+a).replace(b,"  uint8_t rv = snes_read(snes, adr);\n  snes_runCycles(snes, 4);\n  if (g_rd_hook) g_rd_hook(adr, rv);\n  return rv;")
open(p,'w').write(s)
PY
