#!/bin/sh
# Monta em /tmp/fastcore uma copia do nucleo LakeSnes para explorar: igual ao da Bancada, mais (1) pular o desenho
# das linhas (o proprio upstream marca o ponto em ppu_runLine) e (2) leitura do banco do PC, para saber o modo do jogo.
# So serve para jogar depressa; toda gravacao e conferida depois no nucleo original com tools/bancada_replay.py.
set -e
R="$(cd "$(dirname "$0")/../.." && pwd)"
N="${AP_NUCLEO:-/tmp/fastcore}"; RUN="${AP_RUN:-/tmp/ap}"
rm -rf "$N/lakesnes" && mkdir -p "$N" "$RUN/ck" && cp -r "$R/oracle/lakesnes" "$N"/ && cp "$R/bancada/bench_ff6.c" "$N"/
cd "$N"
python3 - <<'PY'
p='lakesnes/ppu.c'; s=open(p).read()
a="  // NOTE: if frameskipping, return here. (ppu_evaluateSprites() must run regardless)"
assert a in s
s=s.replace(a,"  if(g_skip_render) return;",1).replace("void ppu_runLine(Ppu* ppu, int line) {","int g_skip_render = 0;\nvoid ppu_runLine(Ppu* ppu, int line) {",1)
open(p,'w').write(s)
open('bench_ff6.c','a').write('\n#include "cpu.h"\nextern int g_skip_render;\nvoid bench_skip(int v){g_skip_render=v;}\nvoid bench_run_n(uint32_t mask,int n){bench_set_buttons(mask);for(int i=0;i<n;i++)snes_runFrame(g);}\nuint32_t bench_pc(void){return ((uint32_t)g->cpu->k<<16)|g->cpu->pc;}\n')
# (3) carregar estado: o LakeSnes nao refaz a tabela de tempo de acesso ($420D, FastROM). Sem isto, estado carregado em
# nucleo novo roda em SlowROM e a gravacao diverge ja no 1o quadro (causa achada em 2026-12-24).
s=open('bench_ff6.c').read(); a="int ok = g && snes_loadState(g, data, (int)len) ? 1 : 0;"
assert a in s
s=s.replace(a,"uint8_t antes = g ? g->fastMem : 0;\n  "+a+"\n  if (ok && g->fastMem != antes) { uint8_t f = g->fastMem, o = g->openBus; g->fastMem = !f; snes_write(g, 0x420d, f); g->openBus = o; }",1)
open('bench_ff6.c','w').write(s)
PY
gcc -O3 -shared -fPIC -I lakesnes -o libfast.so bench_ff6.c lakesnes/*.c -lm
echo "$N/libfast.so"
