#include "espelho.h"
#include "ritmo.h"
#include <stdlib.h>
#include <string.h>

#define CICLOS_POR_SEGUNDO (32040 * 32)
#define QUADRO (CICLOS_POR_SEGUNDO / QUADROS_POR_SEGUNDO)
#define ATRAS (1.75 * QUADRO)                 /* quanto o jogo vai na frente: ele anda um quadro inteiro de uma vez */
#define SOZINHO (CICLOS_POR_SEGUNDO / 2)      /* quanto a copia toca sem noticias do jogo */
#define LONGE (6 * QUADRO)                    /* o jogo disparou (Tab): vai atras, com o som apertado */
#define PERDIDO (40 * QUADRO)

static bool poe(Recados* l, Recado r) {
  if (l->n == l->cabe) {
    int cabe = l->cabe ? l->cabe * 2 : 256;
    Recado* m = realloc(l->r, (size_t)cabe * sizeof *m);
    if (!m) return false;
    l->r = m; l->cabe = cabe;
  }
  l->r[l->n++] = r;
  return true;
}

bool recados_junta(Recados* a, const Recados* b) {
  for (int i = 0; i < b->n; i++) if (!poe(a, b->r[i])) return false;
  return true;
}

/* ---- do lado do jogo ---- */
static void anota(Caderno* c, int tipo, int v) {
  const MgSpc* p = c->refaz ? NULL : som_c(c->jogo);
  if (p && !poe(&c->novos, (Recado){ c->jogo->som.ciclo, p->taken, (uint8_t)tipo, (uint8_t)v })) c->refaz = true;
}
static void porta(void* u, unsigned qual, uint8_t v) { anota(u, (int)qual, v); }

void caderno_liga(Caderno* c, Console* jogo) {
  c->jogo = jogo; c->novos.n = 0; c->refaz = true; c->hora = 0; c->pegou = 0;
  if (jogo) { jogo->ouve_porta = porta; jogo->quem_porta = c; }
}
void caderno_cala(Caderno* c, int quais) { if (c->jogo) anota(c, CALOU, quais); }
void caderno_quadro(Caderno* c) {
  const MgSpc* p = c->jogo ? som_c(c->jogo) : NULL;
  if (!p) return;
  if (c->jogo->som.ciclo < c->hora || p->taken < c->pegou) c->refaz = true; /* outro ponto da partida */
  c->hora = c->jogo->som.ciclo; c->pegou = p->taken;
  anota(c, FIM_DO_QUADRO, 0);
}

/* ---- do lado do som ---- */
bool espelho_troca(Espelho* e, const SomCopia* nova) {
  e->som = *nova;
  som_copia_ajeita(&e->som);
  e->fila.n = e->em = 0;
  e->jogo = e->som.chip.ciclo; e->desvio = 0;
  e->devido = 0; e->media = ATRAS; e->sobrando = 0;
  e->pede = false; e->esperando = true;
  return e->vale = true;
}

void espelho_recebe(Espelho* e, const Recados* r, uint64_t jogo) {
  if (e->em) {
    e->fila.n -= e->em;
    memmove(e->fila.r, e->fila.r + e->em, (size_t)e->fila.n * sizeof *e->fila.r);
    e->em = 0;
  }
  /* o jogo voltou de uma parada: segue daqui, com a mesma dianteira de sempre */
  if ((int64_t)(e->som.chip.ciclo - jogo - e->desvio) > 2 * QUADRO) {
    e->desvio = e->som.chip.ciclo + (uint64_t)ATRAS - jogo;
    e->media = ATRAS;
  }
  int antes = e->fila.n;
  if (!recados_junta(&e->fila, r)) { e->pede = true; return; }
  for (int i = antes; i < e->fila.n; i++) e->fila.r[i].quando += e->desvio;
  e->jogo = jogo + e->desvio;
}

static void entrega(Espelho* e) {
  MgSpc* p = &e->som.p;
  uint64_t hora = e->som.chip.ciclo;
  for (; e->em < e->fila.n; e->em++) {
    const Recado* r = &e->fila.r[e->em];
    if (r->quando > hora) return;
    if ((int32_t)(p->taken - r->pegou) < 0) { if (hora - r->quando > CICLOS_POR_SEGUNDO) e->pede = true; return; }
    if (r->tipo < CALOU) e->som.chip.entra[r->tipo] = r->v;
    else if (r->tipo == CALOU) mg_spc_mute(p, r->v & 1, r->v & 2, r->v & 4);
    /* adiantada, a copia pode atender um pedido antes do jogo; sempre a mais, ela atendeu o que o jogo perdeu */
    else if (p->taken == r->pegou) e->sobrando = 0;
    else if (++e->sobrando > 60) e->pede = true;
  }
}

bool espelho_som(Espelho* e, int16_t* a, int n) {
  if (!e->vale) return false;
  double falta = (double)(int64_t)(e->jogo - e->som.chip.ciclo);
  if (e->esperando) {
    if (falta < ATRAS) return false;
    e->esperando = false;
  }
  if (falta < -(double)SOZINHO) return false;
  if (falta > PERDIDO) e->pede = true;
  e->media += (falta - e->media) * 0.05;
  double acerta = (e->media - ATRAS) / 200, maior = QUADRO / 200; /* ate 0,5%, que nao se ouve */
  acerta = acerta < -maior ? -maior : acerta > maior ? maior : acerta;
  if (falta > LONGE) { acerta = falta - ATRAS; if (acerta > 2.5 * QUADRO) acerta = 2.5 * QUADRO; e->media = ATRAS; }
  e->devido += QUADRO + acerta;
  uint64_t era = e->som.chip.ciclo, ate = era + (uint64_t)e->devido;
  while (e->som.chip.ciclo < ate) { entrega(e); som_copia_anda(&e->som); }
  e->devido -= (double)(e->som.chip.ciclo - era);
  chip_quadro(&e->som.chip);
  chip_entrega(&e->som.chip, a, n);
  return true;
}

void espelho_solta(Espelho* e) { free(e->fila.r); memset(e, 0, sizeof *e); }
