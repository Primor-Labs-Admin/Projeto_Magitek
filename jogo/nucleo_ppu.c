/* O PPU do LakeSnes sem nenhuma mudanca no arquivo original: ele e incluido aqui para que a interface possa
 * (1) saber que camada venceu em cada pixel e (2) ter duas instancias no mesmo processo. A segunda precisa disto porque
 * o brilho atual e uma variavel unica do arquivo (bright_now), e nao da instancia. (3) Na batalha, cada linha da arena
 * e desenhada mais uma vez sem as janelas do jogo; o estado do PPU volta exatamente ao que era. */
#include <stdbool.h>
#include <stddef.h>
#define ppu_runLine ppu_runLine_original
#include "../oracle/lakesnes/ppu.c"
#undef ppu_runLine
#include "nucleo.h"

uint8_t nucleo_camada[TELA_A][TELA_L];
bool nucleo_quer_camada;
bool nucleo_sem_creditos;
int nucleo_brilho; /* o jogo de campo apaga a tela no fim de cada quadro, entao so vale o que as linhas mostraram */

uint32_t nucleo_arena[TELA_A][TELA_L];
uint32_t nucleo_chao[TELA_A][TELA_L];
uint32_t nucleo_beira[TELA_A][2 * BEIRA];
Linha nucleo_linha[TELA_A + 1];
bool nucleo_quer_arena;
bool nucleo_sem_mao;

bool nucleo_quer_cena;
bool nucleo_cena_tem[TELA_A];
uint32_t nucleo_cena[TELA_A][TELA_L];

#define MAPA_MENU 0x7000    /* onde a batalha guarda as janelas de baixo */
#define MAPA_AVISO 0x0c00   /* e a janela de cima, na camada das animacoes */
/* tudo menos as memorias de video, que so mudam nas poucas celulas devolvidas a mao */
#define INICIO_ESTADO offsetof(Ppu, objPriority)
#define TAM_ESTADO (offsetof(Ppu, pixelBuffer) - INICIO_ESTADO)

/* Desenha a linha de novo com outra configuracao, sem que o jogo perceba, e copia o resultado. */
static void copia_linha(Ppu* ppu, int linha, uint32_t* saida) {
  ppu_runLine_original(ppu, linha);
  const uint32_t* o = (const uint32_t*)&ppu->pixelBuffer[((linha - 1) + (ppu->evenFrame ? 0 : 239)) * 2048];
  for (int x = 0; x < TELA_L; x++) saida[x] = 0xff000000u | (o[2 * x + 1] & 0xffffffu);
}

#include "largo.c"

/* a janela de aviso cobre celulas inteiras da camada 1: canto 28b0, topo ate 28b3, pe em 28b8 */
Aviso nucleo_aviso(const Ppu* ppu) {
  Aviso v = { 0, 0, 0, 0 };
  const uint16_t* m = ppu->vram + MAPA_AVISO;
  for (int y = 0; y < 8; y++) for (int x = 0; x < 31; x++) {
    if (m[y * 32 + x] != 0x28b0) continue;
    int d = x + 1, b = y + 1;
    while (d < 31 && m[y * 32 + d] != 0x28b3) d++;
    while (b < 20 && m[b * 32 + x] != 0x28b8) b++;
    if (m[y * 32 + d] != 0x28b3 || m[b * 32 + x] != 0x28b8) continue;
    v.x = x; v.y = y; v.l = d - x + 1; v.a = b - y + 1;
    return v;
  }
  return v;
}

/* Quem entra, sai ou ataca passando da borda da tela original: o pedaco que ficava cortado. */
static void sprites_da_beira(const Ppu* ppu, int linha) {
  uint16_t cor[TELA_L + 2 * BEIRA] = { 0 };
  uint8_t prio[TELA_L + 2 * BEIRA];
  uint32_t* d = nucleo_beira[linha - 1];
  if (largo_quer && ppu->layer[4].mainScreenEnabled && !ppu->forcedBlank)
    for (int i = 127; i >= 0; i--) tira_sprite(ppu, ppu->oam, ppu->highOam, 0, i, linha - 1, -BEIRA, TELA_L + 2 * BEIRA, cor, prio);
  uint32_t luz = bright_lut[ppu->brightness & 15];
  for (int k = 0; k < 2 * BEIRA; k++) {
    int c = cor[k < BEIRA ? k : k + TELA_L], v = ppu->cgram[c & 255], r = v & 31, g = v >> 5 & 31, b = v >> 10 & 31;
    d[k] = !c ? 0 : 0xff000000u | (((uint32_t)(r << 3 | r >> 2) * luz) >> 16) << 16 | (((uint32_t)(g << 3 | g >> 2) * luz) >> 16) << 8 | ((uint32_t)(b << 3 | b >> 2) * luz) >> 16;
  }
}

static void linha_da_arena(Ppu* ppu, int linha) {
  static uint8_t antes[TAM_ESTADO];
  static uint16_t guarda[64];
  if (linha > ARENA_Y + ARENA_A || linha <= ARENA_Y || ppu->bgLayer[1].tilemapAdr == MAPA_MENU) return;
  memcpy(antes, (uint8_t*)ppu + INICIO_ESTADO, TAM_ESTADO);
  /* o jogo esconde 8 pixels de cada lado; o cenario continua ali */
  if (ppu->window1left == 8 && ppu->window1right == 0xf7) { ppu->window1left = 0; ppu->window1right = 255; }
  Aviso v = nucleo_aviso(ppu);
  int ly = (linha + ppu->bgLayer[0].vScroll) >> 3 & 31;
  uint16_t *m1 = NULL, *m3 = NULL;
  if (v.l && ppu->bgLayer[0].tilemapAdr == MAPA_AVISO && ly >= v.y && ly < v.y + v.a) {
    m1 = ppu->vram + MAPA_AVISO + ly * 32;
    m3 = ppu->vram + ppu->bgLayer[2].tilemapAdr + ((linha + ppu->bgLayer[2].vScroll) >> 3 & 31) * 32;
    memcpy(guarda, m1, 64); memcpy(guarda + 32, m3, 64);
    for (int x = v.x; x < v.x + v.l; x++) m1[x] = 0x02ee;
    for (int x = 0; x < 32; x++) m3[x] = 0x01ee;
  }
  uint16_t some[128], onde[128];
  int maos = 0;
  if (nucleo_sem_mao) for (int i = 0; i < 128; i++) if ((ppu->oam[2 * i + 1] & 0x1ff) == MAO) {
    onde[maos] = (uint16_t)(2 * i); some[maos++] = ppu->oam[2 * i];
    ppu->oam[2 * i] = 0xf000;
  }
  copia_linha(ppu, linha, nucleo_arena[linha - 1]);
  sprites_da_beira(ppu, linha);
  for (int i = 0; i < maos; i++) ppu->oam[onde[i]] = some[i];
  /* so o cenario, para continuar a paisagem alem das bordas sem repetir personagens */
  ppu->layer[0].mainScreenEnabled = ppu->layer[2].mainScreenEnabled = ppu->layer[4].mainScreenEnabled = false;
  layerCache[0] = layerCache[1] = layerCache[2] = layerCache[3] = -1;
  bool inteira = linha > ARENA_Y + ARENA_A - CHAO_A;
  const uint32_t* o = (const uint32_t*)&ppu->pixelBuffer[((linha - 1) + (ppu->evenFrame ? 0 : 239)) * 2048];
  for (int x = 0; x < TELA_L; x++) {
    if (!inteira && x == BEIRA) x = TELA_L - BEIRA;
    ppu_handlePixel(ppu, x, linha);
    nucleo_chao[linha - 1][x] = 0xff000000u | (o[2 * x + 1] & 0xffffffu);
  }
  if (m1) { memcpy(m1, guarda, 64); memcpy(m3, guarda + 32, 64); }
  memcpy((uint8_t*)ppu + INICIO_ESTADO, antes, TAM_ESTADO);
}

/* No campo, o jogo troca os mapas e as contas de cor so nas linhas da janela. Nelas a cena e desenhada de novo com a
 * configuracao da ultima linha livre, que pode ser do quadro anterior quando a janela esta no alto. */
static void linha_da_cena(Ppu* ppu, int linha) {
  static uint8_t antes[TAM_ESTADO];
  static Livre livre;
  nucleo_cena_tem[linha - 1] = false;
  if (ppu->forcedBlank) return;
  if (!linha_com_janela(ppu)) { if (linha_livre(ppu, linha)) livre_guarda(&livre, ppu); return; }
  if (!livre.tem) return;
  memcpy(antes, (uint8_t*)ppu + INICIO_ESTADO, TAM_ESTADO);
  livre_poe(&livre, ppu);
  copia_linha(ppu, linha, nucleo_cena[linha - 1]);
  memcpy((uint8_t*)ppu + INICIO_ESTADO, antes, TAM_ESTADO);
  nucleo_cena_tem[linha - 1] = true;
}

void nucleo_prepara_ppu(const Snes* s) { largo_prepara(s); }

void ppu_runLine(Ppu* ppu, int linha) {
  bright_now = bright_lut[ppu->brightness & 15];
  if (nucleo_quer_arena && linha >= 1 && linha <= TELA_A) {
    Linha* l = &nucleo_linha[linha];
    for (int i = 0; i < 3; i++) {
      const BgLayer* b = &ppu->bgLayer[i];
      l->mapa[i] = b->tilemapAdr; l->h[i] = b->hScroll; l->v[i] = b->vScroll;
      l->largo[i] = b->tilemapWider; l->alto[i] = b->tilemapHigher;
    }
    l->menu = ppu->bgLayer[1].tilemapAdr == MAPA_MENU && (ppu->mode == 1 || ppu->mode == 2); /* 2: caca-niqueis */
    l->apagada = ppu->forcedBlank;
    linha_da_arena(ppu, linha);
  }
  if (nucleo_quer_cena && linha >= 1 && linha <= TELA_A) linha_da_cena(ppu, linha);
  bool creditos = ppu->layer[2].mainScreenEnabled;
  if (nucleo_sem_creditos) ppu->layer[2].mainScreenEnabled = false;
  ppu_runLine_original(ppu, linha);
  largo_linha(ppu, linha, (const uint32_t*)&ppu->pixelBuffer[((linha - 1) + (ppu->evenFrame ? 0 : 239)) * 2048]);
  ppu->layer[2].mainScreenEnabled = creditos;
  if (!ppu->forcedBlank && ppu->brightness > nucleo_brilho) nucleo_brilho = ppu->brightness;
  if (linha < 1 || linha > TELA_A || !(nucleo_quer_camada || (nucleo_quer_arena && linha > ARENA_Y + ARENA_A))) return;
  uint8_t* saida = nucleo_camada[linha - 1];
  if (ppu->forcedBlank) { memset(saida, 5, TELA_L); return; }
  layerCache[0] = layerCache[1] = layerCache[2] = layerCache[3] = -1;
  for (int x = 0; x < TELA_L; x++) {
    int r, g, b;
    for (int k = 0; k < 6; k++) bg_window_state[k] = ppu_getWindowState(ppu, k, x);
    saida[x] = (uint8_t)ppu_getPixel(ppu, x, linha, false, &r, &g, &b);
  }
}
