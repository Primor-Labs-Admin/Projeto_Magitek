#include "som_c.h"

#include <string.h>

#define PASSO 16 /* ciclos do som (1 MHz) entre duas olhadas do programa */
#define LACO 0x0272 /* onde o original espera o relogio */

static Apu* apu;
static bool nosso;
static unsigned ocupado; /* ciclos que o original ainda estaria gastando no que o C ja fez */
static MgSpc p;
static MgSpcTell ouvinte;
static void* de_quem;

static uint8_t le(void* u, uint16_t reg) { return apu_read(u, reg); }
static void escreve(void* u, uint16_t reg, uint8_t v) { apu_write(u, reg, v); }
static void avisa(void* u, MgSpcEvent o_que, unsigned a, unsigned b) { (void)u; if (ouvinte) ouvinte(de_quem, o_que, a, b); }

static int roda(Apu* a) {
  if (!nosso) {
    const Spc* s = a->spc;
    if (s->pc != LACO || s->step || s->sp != 0xff || s->p || s->resetWanted || s->stopped) return 0;
    mg_spc_adopt(&p);
    nosso = true;
  }
  /* de pouco em pouco: passar da hora que o LakeSnes pediu estragaria a divisao do som em quadros */
  if (ocupado > PASSO) { ocupado -= PASSO; return PASSO; }
  ocupado = mg_spc_run(&p);
  return PASSO;
}

void som_c_liga(Snes* s, bool novo) {
  som_c_desliga();
  apu = s->apu;
  memset(&p, 0, sizeof p);
  p.m = apu->ram; p.in = le; p.out = escreve; p.tell = avisa; p.user = apu;
  nosso = novo;
  ocupado = 0;
  if (novo) mg_spc_power(&p);
  apu->programa = roda;
}

void som_c_desliga(void) {
  if (apu) apu->programa = NULL;
  apu = NULL;
  nosso = false;
}

bool som_c_prepara_estado(void) {
  if (!apu || !nosso) return true;
  MgSpcPlace onde;
  if (!mg_spc_place(&p, &onde)) return false;
  Spc* s = apu->spc;
  s->pc = onde.pc; s->sp = onde.sp; s->a = onde.a; s->x = onde.x; s->y = 0;
  s->c = s->z = s->v = s->n = s->i = s->h = s->p = s->b = s->stopped = s->resetWanted = false;
  s->step = s->bstep = 0;
  return true;
}

MgSpc* som_c(void) { return nosso ? &p : NULL; }
void som_c_ouve(MgSpcTell tell, void* user) { ouvinte = tell; de_quem = user; }
