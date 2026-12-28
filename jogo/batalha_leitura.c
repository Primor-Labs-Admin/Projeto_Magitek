/* O que o jogo esta mostrando nas janelas da batalha, lido dos mapas de blocos e da memoria. */
#include <stdio.h>
#include <string.h>
#include "batalha.h"
#include "dados.h"

LinhaTexto bat_linha[BAT_LINHAS];
int bat_linhas;
char bat_aviso[4][64];
int bat_avisos;
bool bat_aviso_curto, bat_aviso_cru;
char bat_fala[4][64];
int bat_falas; /* -1: ha uma fala, mas nao deu para ler */

static uint16_t bloco(const Video* p, const Linha* l, int camada, int x, int y) {
  int a = l->mapa[camada] + (y >> 3 & 31) * 32 + (x >> 3 & 31);
  if (l->largo[camada] && x & 256) a += 0x400;
  if (l->alto[camada] && y & 256) a += l->largo[camada] ? 0x800 : 0x400;
  return p->vram[a & 0x7fff];
}

/* Um texto so conta se o jogador o ve: o jogo guarda janelas prontas atras das outras. */
static bool a_vista(int camada, int x, int y) {
  for (int j = y; j < y + 8 && j < TELA_A; j++) for (int i = x; i < x + 8; i++) if (nucleo_camada[j][i] == camada) return true;
  return false;
}

static void le_janelas(const Video* p) {
  bat_linhas = 0;
  for (int c = 2; c >= 0; c -= 2) for (int l = ARENA_Y + ARENA_A + 1; l <= TELA_A - 7; l++) {
    const Linha* r = &nucleo_linha[l];
    if (!r->menu || r->v[c] != nucleo_linha[l + 7].v[c] || ((l + r->v[c]) & 7)) continue;
    LinhaTexto t;
    bool tem = false;
    t.y = l - 1; t.camada = c;
    for (int k = 0; k < 32; k++) {
      uint16_t b = bloco(p, r, c, k * 8 + (r->h[c] & 0x3ff), l + r->v[c]);
      t.letra[k] = (uint8_t)b; t.cor[k] = b >> 10 & 7;
      if (!(b & 0x100) || t.letra[k] == 0xff || !a_vista(c, k * 8, t.y)) t.letra[k] = 0xff;
      else if (t.letra[k] != 0xee) tem = true;
    }
    if (tem && bat_linhas < BAT_LINHAS) bat_linha[bat_linhas++] = t;
  }
}

/* ---- janela de cima: o texto vem desenhado com a fonte de largura variavel da ROM ---- */

#define GLIFOS 160 /* codigos 80 a FF e, so com um mod de idioma, 20 a 3F */
static uint16_t glifo[GLIFOS][11];
static uint8_t largura[GLIFOS];

static int codigo(int g) { return g < 128 ? 0x80 + g : g - 128 + 0x20; }

static void prepara_glifos(void) {
  for (int g = 0; g < GLIFOS; g++) {
    int c = (codigo(g) - 0x60) & 255;
    const uint8_t* d = rom + 0x48e00 + 22 * c;
    bool nova = *letra_nova[0][codigo(g)];
    largura[g] = nova || (g < 80 && g != 72) ? rom[0x48fc0 + c] : 0;
    for (int y = 0; y < 11; y++) glifo[g][y] = (uint16_t)((d[2 * y] | d[2 * y + 1] << 8) << 4); /* bit 15 = primeira coluna */
  }
}

/* pontos acesos da linha y, a partir da coluna x, em 12 bits */
static uint16_t pontos(const uint8_t* linha, int x, int n) {
  uint16_t v = 0;
  for (int i = 0; i < n; i++) v = (uint16_t)(v | (x + i < 256 && linha[x + i] ? 0x8000 >> i : 0));
  return v;
}

/* devolve quantos glifos nao foram reconhecidos */
static int le_linha(uint8_t (*m)[256], int y, int x, int fim, char* s, int tam) {
  int erros = 0, n = 0, vazio = 0;
  while (x < fim && n < tam - 5) {
    int melhor = -1;
    bool algo = false;
    for (int j = 0; j < 11; j++) if (pontos(m[y + j], x, 1)) algo = true;
    if (!algo) { x++; if (++vazio == 4 && n) s[n++] = ' '; continue; }
    for (int g = 0; g < GLIFOS; g++) {
      if (!largura[g] || largura[g] > 12) continue;
      /* a primeira coluna acesa do glifo encosta em x */
      int margem = 0;
      uint16_t u = 0;
      for (int j = 0; j < 11; j++) u |= glifo[g][j];
      if (!u) continue;
      while (!(u << margem & 0x8000)) margem++;
      int w = largura[g] - margem;
      bool ok = w > 0;
      for (int j = 0; ok && j < 11; j++) ok = pontos(m[y + j], x, w) == (uint16_t)(glifo[g][j] << margem);
      if (ok && (melhor < 0 || largura[g] > largura[melhor])) melhor = g;
    }
    if (melhor < 0) { erros++; x++; vazio = 0; continue; }
    const char* l = letra_do_jogo(codigo(melhor));
    size_t k = strlen(l);
    memcpy(s + n, l, k); n += (int)k;
    int margem = 0;
    uint16_t u = 0;
    for (int j = 0; j < 11; j++) u |= glifo[melhor][j];
    while (!(u << margem & 0x8000)) margem++;
    x += largura[melhor] - margem; vazio = 0;
  }
  while (n && s[n - 1] == ' ') n--;
  s[n] = 0;
  return erros;
}

static int le_texto(uint8_t (*m)[256], int fim, char (*t)[64], int* linhas);

static void le_aviso(const Video* p) {
  static uint8_t m[80][256];
  bat_avisos = 0; bat_aviso_cru = false;
  Aviso v = nucleo_aviso(p);
  const Linha* r = &nucleo_linha[ARENA_Y + 40];
  if (!v.l || r->mapa[0] != 0x0c00) return;
  prepara_glifos();
  bat_aviso_curto = v.l < 28;
  memset(m, 0, sizeof m);
  int blocos = p->fundo[2].letras;
  for (int c = 0; c < 9; c++) for (int k = 0; k < 32; k++) {
    uint16_t b = p->vram[r->mapa[2] + c * 32 + k];
    for (int y = 0; y < 8; y++) {
      uint8_t alto = p->vram[(blocos + (b & 0x3ff) * 8 + y) & 0x7fff] >> 8;
      for (int x = 0; x < 8; x++) m[c * 8 + y][k * 8 + x] = alto >> (7 - x) & 1;
    }
  }
  bat_aviso_cru = le_texto(m, 62, bat_aviso, &bat_avisos) > 9;
}

/* Conversa no meio da luta: ocupa a janela de baixo inteira, na cor 4 e com a mesma fonte de largura variavel. */
static void le_fala(const Video* p) {
  static uint8_t m[80][256];
  enum { DE = ARENA_Y + ARENA_A + 1 };
  bat_falas = 0;
  bool tem = false;
  memset(m, 0, sizeof m);
  for (int l = DE; l <= TELA_A && l - DE < 80; l++) {
    const Linha* r = &nucleo_linha[l];
    if (!r->menu || r->apagada) continue;
    for (int x = 0; x < 256; x++) {
      int ex = x + (r->h[2] & 0x3ff), ey = l + r->v[2];
      uint16_t b = bloco(p, r, 2, ex, ey);
      if ((b >> 10 & 7) != 4 || nucleo_camada[l - 1][x] != 2) continue;
      m[l - DE][x] = p->vram[(p->fundo[2].letras + (b & 0x3ff) * 8 + (ey & 7)) & 0x7fff] >> (15 - (ex & 7)) & 1;
      tem |= m[l - DE][x];
    }
  }
  if (!tem) return;
  prepara_glifos();
  if (le_texto(m, 70, bat_fala, &bat_falas) > 9 || !bat_falas) bat_falas = -1;
}

/* Preenche ate quatro linhas; devolve o maior numero de desenhos sem letra numa delas. */
static int le_texto(uint8_t (*m)[256], int fim, char (*t)[64], int* linhas) {
  int pior = 0;
  for (int y = 0; y < fim && *linhas < 4;) {
    int a = 0;
    for (int x = 0; x < 256; x++) a |= m[y][x];
    if (!a) { y++; continue; }
    /* a altura da primeira linha acesa depende das letras: fica a posicao que mais reconhece */
    int menos = 999, onde = y;
    char s[64];
    for (int d = 0; d < 5; d++) {
      if (y - d < 0) break;
      int e = le_linha(m, y - d, 0, 256, s, sizeof s);
      if (s[0] && e < menos) { menos = e; onde = y - d; }
    }
    if (menos < 999) { if (menos > pior) pior = menos; le_linha(m, onde, 0, 256, t[*linhas], sizeof t[0]); ++*linhas; }
    y = onde + 12;
  }
  return pior;
}

void bat_le(const Video* p) {
  le_janelas(p);
  le_aviso(p);
  le_fala(p);
}

void bat_mostra(void) { /* para os testes */
  printf("menu %02x vez %d avisos %d%s\n", ram[0x7bc2], ram[0x62ca], bat_avisos, bat_aviso_curto ? " curto" : "");
  for (int i = 0; i < bat_avisos; i++) printf("  aviso [%s]\n", bat_aviso[i]);
  for (int i = 0; i < bat_falas; i++) printf("  fala [%s]\n", bat_fala[i]);
  for (int i = 0; i < bat_linhas; i++) {
    printf("  %3d c%d [", bat_linha[i].y, bat_linha[i].camada);
    for (int k = 0; k < 32; k++) { const char* s = letra_do_jogo(bat_linha[i].letra[k]); printf("%s", *s ? s : "~"); }
    printf("] ");
    for (int k = 0; k < 32; k++) printf("%d", bat_linha[i].cor[k]);
    puts("");
  }
}
