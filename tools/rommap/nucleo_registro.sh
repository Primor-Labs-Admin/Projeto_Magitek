#!/bin/sh
# Monta uma COPIA do nucleo LakeSnes com registro de execucao/leitura da ROM por endereco (desligado por padrao: reg_ligado(1)
# liga). O registro so observa: nao muda ciclos, memoria nem estado (prova: tools/rommap/prova_registro.py).
# Uso: nucleo_registro.sh PASTA_NOVA   ->   PASTA_NOVA/libreg.so
set -e
R="$(cd "$(dirname "$0")/../.." && pwd)"; N="$1"
[ -n "$N" ] || { echo "diga a pasta"; exit 2; }
mkdir -p "$N"; rm -rf "$N/lakesnes"; cp -r "$R/oracle/lakesnes" "$N"/; cp "$R/bancada/bench_ff6.c" "$R/tools/rommap/registro.h" "$N"/; cp "$R/tools/rommap/registro.h" "$N/lakesnes/"
cd "$N"
python3 - <<'PY'
def troca(p,pares):
    s=open(p).read()
    for a,b,n in pares:
        assert s.count(a)==n,(p,a,s.count(a)); s=s.replace(a,b)
    open(p,'w').write(s)
troca('lakesnes/cpu.c',[
 ('#include "statehandler.h"\n','#include "statehandler.h"\n#include "registro.h"\n',1),
 ('    uint8_t opcode = cpu_readOpcode(cpu);\n    cpu_doOpcode(cpu, opcode);',
  '    if(reg_on) { reg_pc = (cpu->k << 16) | cpu->pc; reg_tipo = REG_OPC; reg_mx = (cpu->mf ? REG_M1 : REG_M0) | (cpu->xf ? REG_X1 : REG_X0); }\n    uint8_t opcode = cpu_readOpcode(cpu);\n    cpu_doOpcode(cpu, opcode);',1),
 ('    cpu_read(cpu, (cpu->k << 16) | cpu->pc);\n    cpu_doInterrupt(cpu);','    reg_tipo = REG_NADA;\n    cpu_read(cpu, (cpu->k << 16) | cpu->pc);\n    cpu_doInterrupt(cpu);',1),
 ('  return cpu_read(cpu, (cpu->k << 16) | cpu->pc++);','  if(reg_on && reg_tipo == REG_DADO) reg_tipo = REG_OPD;\n  return cpu_read(cpu, (cpu->k << 16) | cpu->pc++);',1),
 ('  cpu->intDelay = false;\n  return cpu->read(cpu->mem, adr);','  cpu->intDelay = false;\n  if(!reg_on) return cpu->read(cpu->mem, adr);\n  int t = reg_tipo; reg_tipo = REG_DADO;\n  uint8_t v = cpu->read(cpu->mem, adr);\n  if(t == REG_DADO && adr - reg_pc - 1 < 3) t = REG_OPD; /* imediato: o LakeSnes le o operando por endereco */\n  reg_cpu(adr, t);\n  return v;',1),
 ('    cpu_read(cpu, (cpu->k << 16) | cpu->pc);\n  } else {\n    cpu_idle(cpu);','    reg_tipo = REG_NADA; /* ciclo de interrupcao: leitura sem uso */\n    cpu_read(cpu, (cpu->k << 16) | cpu->pc);\n  } else {\n    cpu_idle(cpu);',1)])
troca('lakesnes/dma.c',[
 ('#include "snes.h"\n','#include "snes.h"\n#include "registro.h"\n',1),
 ('snes_read(dma->snes, (dma->channel[i].aBank << 16) | dma->channel[i].tableAdr++)','(reg_dma((dma->channel[i].aBank << 16) | dma->channel[i].tableAdr, REG_HDMA), snes_read(dma->snes, (dma->channel[i].aBank << 16) | dma->channel[i].tableAdr++))',5),
 ('    uint8_t val = validA ?','    reg_dma((aBank << 16) | aAdr, bAdr == 0x18 || bAdr == 0x19 ? REG_VRAM : bAdr == 0x22 ? REG_CGRAM : bAdr == 0x04 ? REG_OAM : bAdr == 0x80 ? REG_WRAM : REG_HDMA);\n    uint8_t val = validA ?',1),
 ('            dma_transferByte(\n              dma, dma->channel[i].','            reg_hd = 1;\n            dma_transferByte(\n              dma, dma->channel[i].',2)])
s=open('lakesnes/spc.c').read(); a='    spc->opcode = spc_readOpcode(spc);'
assert s.count(a)==1; s=s.replace(a,'    if(reg_on) reg_aram[spc->pc] = 1;\n'+a); s=s.replace('#include "statehandler.h"\n','#include "statehandler.h"\n#include "registro.h"\n',1); open('lakesnes/spc.c','w').write(s)
s=open('lakesnes/ppu.c').read(); a="  // NOTE: if frameskipping, return here. (ppu_evaluateSprites() must run regardless)"; assert s.count(a)==1
s=s.replace(a,"  if(g_skip_render) return;").replace("void ppu_runLine(Ppu* ppu, int line) {","int g_skip_render = 0;\nvoid ppu_runLine(Ppu* ppu, int line) {",1); open('lakesnes/ppu.c','w').write(s)
open('bench_ff6.c','a').write('\n#define REG_AQUI\n#include "registro.h"\nextern int g_skip_render;\nvoid bench_skip(int v){g_skip_render=v;}\nvoid bench_run_n(uint32_t mask,int n){bench_set_buttons(mask);for(int i=0;i<n;i++)snes_runFrame(g);}\nuint32_t reg_pcx(void){return ((uint32_t)g->cpu->k<<16)|g->cpu->pc;}\n')
PY
gcc -O3 -shared -fPIC -I lakesnes -o libreg.so bench_ff6.c lakesnes/*.c -lm 2>/dev/null
echo "$N/libreg.so"
