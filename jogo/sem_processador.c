/* No lugar de cpu.c e spc.c do LakeSnes. O programa nao emula nenhum processador: o jogo e o som sao C (motor_c.c e
 * som_c.c). Sobram os registradores, porque o arquivo de estado os guarda e o resto do LakeSnes marca pedidos de interrupcao
 * neles. As ferramentas de conferencia (tools/jogo/confere_motor.c) usam os originais. */
#include <stdio.h>
#include <stdlib.h>
#include "cpu.h"
#include "spc.h"

static void nunca(void) { fprintf(stderr, "o programa nao tem processador emulado\n"); abort(); }

Cpu* cpu_init(void* mem, CpuReadHandler read, CpuWriteHandler write, CpuIdleHandler idle) {
  Cpu* c = calloc(1, sizeof *c);
  if (!c) abort();
  c->mem = mem; c->read = read; c->write = write; c->idle = idle;
  return c;
}
void cpu_free(Cpu* c) { free(c); }
void cpu_reset(Cpu* c, bool hard) {
  Cpu novo = { .mem = c->mem, .read = c->read, .write = c->write, .idle = c->idle };
  if (hard) *c = novo;
  c->waiting = c->stopped = c->nmiWanted = c->intWanted = c->intDelay = false;
  c->resetWanted = true;
}
void cpu_handleState(Cpu* c, StateHandler* sh) { /* a mesma ordem de cpu.c */
  sh_handleBools(sh, &c->c, &c->z, &c->v, &c->n, &c->i, &c->d, &c->xf, &c->mf, &c->e, &c->waiting, &c->stopped,
    &c->irqWanted, &c->nmiWanted, &c->intWanted, &c->intDelay, &c->resetWanted, NULL);
  sh_handleBytes(sh, &c->k, &c->db, NULL);
  sh_handleWords(sh, &c->a, &c->x, &c->y, &c->sp, &c->pc, &c->dp, NULL);
}
void cpu_nmi(Cpu* c) { c->nmiWanted = true; }
void cpu_setIrq(Cpu* c, bool pede) { c->irqWanted = pede; }
void cpu_runOpcode(Cpu* c) { (void)c; nunca(); }

Spc* spc_init(void* mem, SpcReadHandler read, SpcWriteHandler write, SpcIdleHandler idle) {
  Spc* s = calloc(1, sizeof *s);
  if (!s) abort();
  s->mem = mem; s->read = read; s->write = write; s->idle = idle;
  return s;
}
void spc_free(Spc* s) { free(s); }
void spc_reset(Spc* s, bool hard) {
  Spc novo = { .mem = s->mem, .read = s->read, .write = s->write, .idle = s->idle };
  if (hard) *s = novo;
  s->stopped = false; s->resetWanted = true; s->step = 0;
}
void spc_handleState(Spc* s, StateHandler* sh) { /* a mesma ordem de spc.c */
  sh_handleBools(sh, &s->c, &s->z, &s->v, &s->n, &s->i, &s->h, &s->p, &s->b, &s->stopped, &s->resetWanted, NULL);
  sh_handleBytes(sh, &s->a, &s->x, &s->y, &s->sp, &s->opcode, &s->dat, &s->param, NULL);
  sh_handleWords(sh, &s->pc, &s->adr, &s->adr1, &s->dat16, NULL);
  sh_handleInts(sh, &s->step, &s->bstep, NULL);
}
void spc_runOpcode(Spc* s) { (void)s; nunca(); }
