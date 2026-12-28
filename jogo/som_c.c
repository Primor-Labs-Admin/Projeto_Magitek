#include "som_c.h"

#include <string.h>

#define PASSO 16 /* ciclos do som (1 MHz) entre duas olhadas do programa */

typedef struct {
  Apu* apu;
  unsigned ocupado; /* ciclos que o original ainda estaria gastando no que o C ja fez */
  MgSpc p;
  MgSpcTell ouvinte;
  void* de_quem;
} Som;
static Som sons[SOM_C_COPIAS];

static Som* de(const Apu* a) {
  for (int i = 0; i < SOM_C_COPIAS; i++) if (sons[i].apu == a) return &sons[i];
  return NULL;
}
static uint8_t le(void* u, uint16_t reg) { return apu_read(((Som*)u)->apu, reg); }
static void escreve(void* u, uint16_t reg, uint8_t v) { apu_write(((Som*)u)->apu, reg, v); }
static void avisa(void* u, MgSpcEvent o_que, unsigned a, unsigned b) { Som* s = u; if (s->ouvinte) s->ouvinte(s->de_quem, o_que, a, b); }

static int roda(Apu* a) {
  Som* s = de(a);
  /* de pouco em pouco: passar da hora que o LakeSnes pediu estragaria a divisao do som em quadros */
  if (s->ocupado > PASSO) { s->ocupado -= PASSO; return PASSO; }
  s->ocupado = mg_spc_run(&s->p);
  return PASSO;
}

void som_c_liga(Snes* snes, bool novo) {
  Som* s = de(snes->apu);
  if (!s && !(s = de(NULL))) return;
  uint8_t musica = s->p.mute_song, efeitos = s->p.mute_effects;
  bool mesmo = s->apu != NULL;
  s->apu = snes->apu;
  s->ocupado = 0;
  memset(&s->p, 0, sizeof s->p);
  if (mesmo) { s->p.mute_song = musica; s->p.mute_effects = efeitos; }
  s->p.m = s->apu->ram; s->p.in = le; s->p.out = escreve; s->p.tell = avisa; s->p.user = s;
  /* Um estado antigo pode ter parado o original no meio de uma batida; ela se perde, e a musica segue na proxima. Se o
   * programa de som ainda nem tinha chegado, o console acabou de ligar. */
  if (novo || (snes->apu->spc->pc >= 0xffc0 && s->apu->romReadable)) mg_spc_power(&s->p); else mg_spc_adopt(&s->p);
  s->apu->programa = roda;
}

void som_c_desliga(Snes* snes) {
  Som* s = de(snes->apu);
  if (!s) return;
  s->apu->programa = NULL;
  memset(s, 0, sizeof *s);
}

bool som_c_parado(const Snes* snes) {
  const Som* s = de(snes->apu);
  return s && s->ocupado <= PASSO && mg_spc_idle(&s->p);
}

bool som_c_prepara_estado(Snes* snes) {
  Som* s = de(snes->apu);
  MgSpcPlace onde;
  if (!s || !mg_spc_place(&s->p, &onde)) return false;
  Spc* c = s->apu->spc;
  c->pc = onde.pc; c->sp = onde.sp; c->a = onde.a; c->x = onde.x; c->y = 0;
  c->c = c->z = c->v = c->n = c->i = c->h = c->p = c->b = c->stopped = c->resetWanted = false;
  c->step = c->bstep = 0;
  return true;
}

MgSpc* som_c(const Snes* snes) { Som* s = de(snes->apu); return s ? &s->p : NULL; }
void som_c_ouve(const Snes* snes, MgSpcTell tell, void* user) { Som* s = de(snes->apu); if (s) { s->ouvinte = tell; s->de_quem = user; } }
