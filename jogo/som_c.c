#include "som_c.h"

#include <string.h>

#define PASSO 16 /* ciclos do som (1 MHz) entre duas olhadas do programa */

typedef struct {
  Console* console;
  unsigned ocupado; /* ciclos que o original ainda estaria gastando no que o C ja fez */
  MgSpc p;
  MgSpcTell ouvinte;
  void* de_quem;
} Som;
static Som sons[SOM_C_COPIAS];

static Som* de(const Console* c) {
  for (int i = 0; i < SOM_C_COPIAS; i++) if (sons[i].console == c) return &sons[i];
  return NULL;
}
static uint8_t le(void* u, uint16_t reg) { return chip_le(&((Som*)u)->console->som, reg); }
static void escreve(void* u, uint16_t reg, uint8_t v) { chip_escreve(&((Som*)u)->console->som, reg, v); }
static void avisa(void* u, MgSpcEvent o_que, unsigned a, unsigned b) { Som* s = u; if (s->ouvinte) s->ouvinte(s->de_quem, o_que, a, b); }

static unsigned roda(void* u) {
  Som* s = u;
  /* de pouco em pouco: passar da hora que o console pediu estragaria a divisao do som em quadros */
  if (s->ocupado > PASSO) { s->ocupado -= PASSO; return PASSO; }
  s->ocupado = mg_spc_run(&s->p);
  return PASSO;
}

void som_c_liga(Console* c, bool novo) {
  Som* s = de(c);
  if (!s && !(s = de(NULL))) return;
  uint8_t musica = s->p.mute_song, efeitos = s->p.mute_effects, fixos = s->p.mute_system;
  bool mesmo = s->console != NULL;
  s->console = c;
  s->ocupado = 0;
  memset(&s->p, 0, sizeof s->p);
  if (mesmo) { s->p.mute_song = musica; s->p.mute_effects = efeitos; s->p.mute_system = fixos; }
  s->p.m = c->som.ram; s->p.in = le; s->p.out = escreve; s->p.tell = avisa; s->p.user = s;
  /* Um estado antigo pode ter parado o original no meio de uma batida; ela se perde, e a musica segue na proxima. Se o
   * programa de som ainda nem tinha chegado, o console acabou de ligar. */
  if (novo || (c->original.som_pc >= 0xffc0 && c->som.rom_inicial)) mg_spc_power(&s->p); else mg_spc_adopt(&s->p);
  c->programa_som = roda; c->quem_som = s;
}

void som_c_desliga(Console* c) {
  Som* s = de(c);
  if (!s) return;
  c->programa_som = NULL;
  memset(s, 0, sizeof *s);
}

bool som_c_parado(const Console* c) {
  const Som* s = de(c);
  return s && s->ocupado <= PASSO && mg_spc_idle(&s->p);
}

bool som_c_prepara_estado(Console* c) {
  Som* s = de(c);
  MgSpcPlace onde;
  if (!s || !mg_spc_place(&s->p, &onde)) return false;
  c->original.som_pc = onde.pc; c->original.som_pilha = onde.sp; c->original.som_a = onde.a; c->original.som_x = onde.x;
  return true;
}

MgSpc* som_c(const Console* c) { Som* s = de(c); return s ? &s->p : NULL; }
void som_c_ouve(const Console* c, MgSpcTell tell, void* user) { Som* s = de(c); if (s) { s->ouvinte = tell; s->de_quem = user; } }

/* ---- copias ---- */
static uint8_t copia_le(void* u, uint16_t onde) { return chip_le(&((SomCopia*)u)->chip, onde); }
static void copia_escreve(void* u, uint16_t onde, uint8_t v) { chip_escreve(&((SomCopia*)u)->chip, onde, v); }
void som_copia_ajeita(SomCopia* c) { c->p.m = c->chip.ram; c->p.in = copia_le; c->p.out = copia_escreve; c->p.tell = NULL; c->p.user = c; }
bool som_c_copia(const Console* de_onde, SomCopia* c) {
  const Som* s = de(de_onde);
  if (!s) return false;
  c->chip = de_onde->som; c->p = s->p; c->ocupado = s->ocupado;
  som_copia_ajeita(c);
  return true;
}
void som_copia_anda(SomCopia* c) {
  if (c->ocupado > PASSO) c->ocupado -= PASSO; else c->ocupado = mg_spc_run(&c->p);
  chip_anda(&c->chip, PASSO);
}
