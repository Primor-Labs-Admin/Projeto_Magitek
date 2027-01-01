/* A imagem de cada quadro, linha a linha, e o que a interface tira dela: (1) que camada venceu em cada ponto; (2) na
 * batalha, a arena sem as janelas do jogo; (3) no campo, a cena por baixo da janela de conversa; (4) a tela larga. O jogo
 * nao percebe nada disso: a configuracao do video volta exatamente ao que era. */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "nucleo.h"

uint8_t nucleo_camada[TELA_A][TELA_L];
bool nucleo_quer_camada;
bool nucleo_sem_creditos;
bool nucleo_sem_imagem;
int nucleo_brilho; /* o jogo de campo apaga a tela no fim de cada quadro, entao so vale o que as linhas mostraram */

uint32_t nucleo_arena[TELA_A][COMP_L];
uint32_t nucleo_chao[TELA_A][COMP_L];
Linha nucleo_linha[TELA_A + 1];
bool nucleo_quer_arena;
bool nucleo_sem_mao;
bool nucleo_so_cenario; /* nos testes: a luta sem ninguem, para fotografar o fundo */

bool nucleo_quer_cena;
bool nucleo_cena_tem[TELA_A];
uint32_t nucleo_cena[TELA_A][TELA_L];

#define MAPA_MENU 0x7000    /* onde a batalha guarda as janelas de baixo */
#define MAPA_AVISO 0x0c00   /* e a janela de cima, na camada das animacoes */
/* tudo menos as memorias de video, que so mudam nas poucas celulas devolvidas a mao */
#define AJUSTES_DE offsetof(Video, vram_em)
#define AJUSTES_N (sizeof(Video) - AJUSTES_DE)
typedef struct { uint8_t v[AJUSTES_N]; } Ajustes;
static Ajustes ajustes(const Video* v) { Ajustes a; memcpy(a.v, (const uint8_t*)v + AJUSTES_DE, AJUSTES_N); return a; }
static void devolve(Video* v, const Ajustes* a) { memcpy((uint8_t*)v + AJUSTES_DE, a->v, AJUSTES_N); }

#include "largo.c"

/* a janela de aviso cobre celulas inteiras da camada 1: canto 28b0, topo ate 28b3, pe em 28b8 */
Aviso nucleo_aviso(const Video* v) {
  Aviso r = { 0, 0, 0, 0 };
  const uint16_t* m = v->vram + MAPA_AVISO;
  for (int y = 0; y < 8; y++) for (int x = 0; x < 31; x++) {
    if (m[y * 32 + x] != 0x28b0) continue;
    int d = x + 1, b = y + 1;
    while (d < 31 && m[y * 32 + d] != 0x28b3) d++;
    while (b < 20 && m[b * 32 + x] != 0x28b8) b++;
    if (m[y * 32 + d] != 0x28b3 || m[b * 32 + x] != 0x28b8) continue;
    return (Aviso){ x, y, d - x + 1, b - y + 1 };
  }
  return r;
}

#include "luta_larga.c"

static void linha_da_arena(Video* v, int linha) {
  uint16_t guarda[64];
  if (linha > ARENA_Y + ARENA_A || linha <= ARENA_Y || v->fundo[1].mapa == MAPA_MENU) return;
  const Ajustes antes = ajustes(v);
  /* o jogo esconde 8 pixels de cada lado; o cenario continua ali */
  if (v->janela[0] == 8 && v->janela[1] == 0xf7) { v->janela[0] = 0; v->janela[1] = 255; }
  Aviso a = nucleo_aviso(v);
  int ly = (linha + v->fundo[0].v) >> 3 & 31;
  uint16_t *m1 = NULL, *m3 = NULL;
  if (a.l && v->fundo[0].mapa == MAPA_AVISO && ly >= a.y && ly < a.y + a.a) {
    m1 = v->vram + MAPA_AVISO + ly * 32;
    m3 = v->vram + v->fundo[2].mapa + ((linha + v->fundo[2].v) >> 3 & 31) * 32;
    memcpy(guarda, m1, 64); memcpy(guarda + 32, m3, 64);
    for (int x = a.x; x < a.x + a.l; x++) m1[x] = 0x02ee;
    for (int x = 0; x < 32; x++) m3[x] = 0x01ee;
  }
  uint16_t some[128], onde[128];
  int maos = 0;
  if (nucleo_sem_mao) for (int i = 0; i < 128; i++) if ((v->lista[2 * i + 1] & 0x1ff) == MAO) {
    onde[maos] = (uint16_t)(2 * i); some[maos++] = v->lista[2 * i];
    v->lista[2 * i] = 0xf000;
  }
  if (nucleo_so_cenario) { v->tela &= (uint8_t)~(1 | 4 | 1 << C_FIGURAS); v->outra &= (uint8_t)~(1 | 4 | 1 << C_FIGURAS); }
  luta_linha(v, linha, a, nucleo_arena[linha - 1]);
  for (int i = 0; i < maos; i++) v->lista[onde[i]] = some[i];
  /* so o cenario, para continuar a paisagem alem das bordas sem repetir personagens */
  v->tela &= (uint8_t)~(1 | 4 | 1 << C_FIGURAS);
  v->outra &= (uint8_t)~(1 << C_FIGURAS); /* golpe e magia entram na soma de cores: sem isto apareceriam de ponta-cabeca no chao */
  for (int i = 0; i < 3; i += 2) if (!efeito[i].cheia) v->outra &= (uint8_t)~(1 << i);
  if (linha > ARENA_Y + ARENA_A - CHAO_A) luta_linha(v, linha, a, nucleo_chao[linha - 1]);
  if (m1) { memcpy(m1, guarda, 64); memcpy(m3, guarda + 32, 64); }
  devolve(v, &antes);
}

/* No campo, o jogo troca os mapas e as contas de cor so nas linhas da janela. Nelas a cena e desenhada de novo com a
 * configuracao da ultima linha livre, que pode ser do quadro anterior quando a janela esta no alto. */
static void linha_da_cena(Video* v, int linha) {
  static Livre livre;
  nucleo_cena_tem[linha - 1] = false;
  if (v->apagado) return;
  if (!linha_com_janela(v)) { if (linha_livre(v, linha)) livre_guarda(&livre, v); return; }
  if (!livre.tem) return;
  Livre desta;
  livre_guarda(&desta, v);
  livre_poe(&livre, v);
  video_linha(v, linha, nucleo_cena[linha - 1], NULL);
  livre_poe(&desta, v);
  nucleo_cena_tem[linha - 1] = true;
}

void imagem_prepara(const Console* c) { largo_prepara(c); if (nucleo_quer_arena) luta_prepara(c); }

void imagem_linha(Console* c, int linha) {
  Video* v = &c->video;
  if (!v->apagado && v->brilho > nucleo_brilho) nucleo_brilho = v->brilho;
  if (nucleo_sem_imagem) return;
  if (nucleo_quer_arena) {
    Linha* l = &nucleo_linha[linha];
    for (int i = 0; i < 3; i++) {
      const Fundo* f = &v->fundo[i];
      l->mapa[i] = f->mapa; l->h[i] = f->h; l->v[i] = f->v; l->largo[i] = f->largo; l->alto[i] = f->alto;
    }
    l->menu = v->fundo[1].mapa == MAPA_MENU && (v->modo == 1 || v->modo == 2); /* 2: caca-niqueis */
    l->apagada = v->apagado;
    linha_da_arena(v, linha);
  }
  if (nucleo_quer_cena) linha_da_cena(v, linha);
  const uint8_t tela = v->tela;
  if (nucleo_sem_creditos) v->tela &= (uint8_t)~4;
  bool camada = nucleo_quer_camada || (nucleo_quer_arena && linha > ARENA_Y + ARENA_A);
  video_linha(v, linha, c->imagem[linha - 1], camada ? nucleo_camada[linha - 1] : NULL);
  largo_linha(c, linha, c->imagem[linha - 1]);
  v->tela = tela;
}
