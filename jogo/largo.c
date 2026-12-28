/* Tela larga, linha a linha. Entra em nucleo_ppu.c, porque usa as tabelas do PPU do LakeSnes. As contas sao as mesmas
 * dele (camadas, prioridades, janelas, soma de cores, mosaico), escritas para qualquer coluna, e nao so de 0 a 255; com
 * largo_confere, as 240 do meio sao refeitas tambem e comparadas com as do emulador. */
#include <math.h>
#include "largo.h"

int largo_quer;
bool largo_confere;
long largo_pontos, largo_erros;

/* configuracao de uma linha sem a janela de conversa */
typedef struct { BgLayer fundo[4]; Layer camada[5]; WindowLayer corte[6]; uint8_t j[4], clip, evita, cor[3], modo; bool soma, menos, meia, conta[6], bg3, tem; } Livre;

static void livre_guarda(Livre* v, const Ppu* p) {
  memcpy(v->fundo, p->bgLayer, sizeof v->fundo); memcpy(v->camada, p->layer, sizeof v->camada);
  memcpy(v->corte, p->windowLayer, sizeof v->corte); memcpy(v->conta, p->mathEnabled, sizeof v->conta);
  v->j[0] = p->window1left; v->j[1] = p->window1right; v->j[2] = p->window2left; v->j[3] = p->window2right;
  v->clip = p->clipMode; v->evita = p->preventMathMode; v->modo = p->mode; v->bg3 = p->bg3priority;
  v->cor[0] = p->fixedColorR; v->cor[1] = p->fixedColorG; v->cor[2] = p->fixedColorB;
  v->soma = p->addSubscreen; v->menos = p->subtractColor; v->meia = p->halfColor;
  v->tem = true;
}

static bool linha_com_janela(const Ppu* p) { return p->bgLayer[0].tilemapAdr == 0x4000 || p->bgLayer[2].tilemapAdr == 0x4400; }
static bool linha_livre(const Ppu* p, int linha) { return linha >= 9 && !linha_com_janela(p) && p->layer[0].mainScreenEnabled; }

enum { NADA, CAMPO, MUNDO };
#define LUZES 208                           /* linhas da lista de luz do campo, a partir da linha 8 da tela */

typedef struct {
  const Snes* de;
  unsigned uso;
  int parte, lado, desvio;                  /* desvio: quanto a imagem larga anda para nao passar da borda do mapa */
  int mapa_e, mapa_d;                       /* primeira coluna da tela dentro do mapa, e a primeira depois dele */
  int h[3], v[3];                           /* rolagem inteira de cada camada; os registradores so tem 10 bits */
  int luz_e[LUZES], luz_d[LUZES];
  bool luz;
  Livre livre;
  Lista fora[2];
  uint8_t grade[0xc000];                    /* as tres camadas do mapa como estao na tela */
  uint32_t px[TELA_A][LARGO_L];
} Lados;

static Lados lados[3];                      /* um por copia do jogo: a partida, a paisagem do menu e a abertura */

static Lados* lados_de(const Snes* s, bool cria) {
  static unsigned vez;
  Lados* l = &lados[0];
  for (int i = 0; i < 3; i++) {
    if (lados[i].de == s) { lados[i].uso = ++vez; return &lados[i]; }
    if (lados[i].uso < l->uso) l = &lados[i];
  }
  if (!cria) return NULL;
  memset(l, 0, sizeof *l);
  l->de = s; l->uso = ++vez;
  return l;
}

static int par(const uint8_t* p) { return p[0] | p[1] << 8; }
static int prende(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

/* As luzes (holofote do grupo, fachos que varrem) param em 0 e 255 na lista do jogo; aqui as bordas seguem alem. */
static void luzes(Lados* l, const uint8_t* w) {
  const uint8_t* t = w + (w[0x566] & 1 ? 0x8e53 : 0x8cb3);
  bool redonda = w[0x77b] & 0x80, fachos = w[0x521] & 0x20;
  l->luz = redonda || fachos;
  if (!l->luz) return;
  for (int i = 0; i < LUZES; i++) { l->luz_e[i] = t[2 * i]; l->luz_d[i] = t[2 * i + 1]; }
  if (fachos) {
    for (int k = 0; k < 2; k++) { /* cada borda e uma reta que comeca dentro da tela */
      int* b = k ? l->luz_d : l->luz_e;
      int n = 0;
      while (n < LUZES && b[n] > 0 && b[n] < 255) n++;
      n &= ~1;
      if (n >= 4 && n < LUZES) for (int i = n; i < LUZES; i++) b[i] = b[0] + (b[n - 1] - b[0]) * i / (n - 1);
    }
  } else for (int i = 0; i < LUZES; i++) {
    int e = l->luz_e[i], d = l->luz_d[i], c = w[0x77d];
    if (e > d) continue;
    if (!e && d < 255) l->luz_e[i] = 2 * c - d;
    else if (e && d == 255) l->luz_d[i] = 2 * c - e;
  }
}

/* Antes de cada quadro: a memoria esta como o jogo a deixou para o que vai aparecer agora. */
static void largo_prepara(const Snes* s) {
  Lados* l = lados_de(s, true);
  const uint8_t* w = s->ram;
  int banco = w[0x1500] == 0x5c ? w[0x1503] : 0;
  int parte = banco == 0xc0 ? CAMPO : banco == 0xee ? MUNDO : NADA;
  if (parte != CAMPO || l->parte != CAMPO) l->livre.tem = false;
  l->parte = parte;
  l->lado = l->parte ? prende(largo_quer, 0, LARGO_LADO) : 0;
  l->desvio = 0;
  l->mapa_e = -9999; l->mapa_d = 9999;
  l->luz = false;
  if (l->parte != CAMPO || !(l->lado || largo_confere)) return;
  for (int i = 0; i < 3; i++) { l->h[i] = (int16_t)par(w + 0x5c + 8 * i) - 8; l->v[i] = (int16_t)par(w + 0x60 + 8 * i); }
  int larg = w[0x53e], volta = w[0x86] + 1; /* volta: em quantas celulas o mapa se repete */
  if (larg > volta) larg = 0;
  if (!larg) l->lado = prende((volta * 16 - LARGO_MEIO) / 2, 0, l->lado); /* sem borda, a sala nao aparece duas vezes */
  else {
    /* a camera do jogo para na borda do mapa; a imagem larga para na mesma borda, e o grupo anda ate perto dela */
    int e = 16 - l->h[0], d = (larg + 1) * 16 - l->h[0];
    if (d - e < LARGO_MEIO + 2 * l->lado) l->lado = prende((d - e - LARGO_MEIO) / 2, 0, l->lado); /* mapa mais estreito que a janela: so ele */
    int vis = LARGO_MEIO + 2 * l->lado, de = 8 - l->lado;
    l->desvio = prende(prende(de, e, d - vis) - de, -l->lado, l->lado);
    l->mapa_e = e; l->mapa_d = d;
  }
  /* quando o mapa muda (porta, lava), o jogo monta a camada nova aos poucos e so troca no fim: os lados trocam junto */
  if (w[0x55a] + w[0x55b] + w[0x55c] <= 1) memcpy(l->grade, w + 0x10000, sizeof l->grade);
  luzes(l, w);
  campo_fora(w, s->cart->rom, l->fora);
}

/* ---- uma linha ---- */

typedef struct { uint16_t cor[LARGO_L]; uint8_t prio[LARGO_L]; } Tira;

static int resto(int a, int b) { int r = a % b; return r < 0 ? r + b : r; }

/* celula de 8 x 8 do mapa inteiro, no formato da memoria de video */
static uint16_t celula(const uint8_t* w, const uint8_t* grade, int i, int x, int y) {
  const uint8_t* f = w + 0x10000;
  int cx = x >> 4 & w[0x86 + 2 * i], cy = (y >> 4 & w[0x87 + 2 * i]) | (i == 1 ? 0x40 : 0), k = (y >> 3 & 1) * 2 + (x >> 3 & 1);
  int c = grade[(i == 2 ? 0x8000 : 0) + cy * 256 + cx];
  if (i < 2) return (uint16_t)par(f + 0xc000 + 0x800 * i + 0x200 * k + 2 * c);
  int alto = (par(f + 0xd000 + (c & 0x3f)) & 0x1c) | (c & 0xc0) | (w[0x522] & 0x80) >> 2;
  return (uint16_t)(alto << 8 | ((c & 0x3f) * 4 + (k ^ c >> 6)));
}

/* No voo, o ceu usa o modo 2: a terceira camada guarda quanto cada coluna de 8 sobe ou desce, e e assim que o horizonte
 * inclina. A tabela so tem as colunas da tela; para fora dela, a reta continua. Devolve o valor, ou -1 se nao ha. */
static int inclina(const Ppu* p, int camada, int coluna) {
  const uint16_t* t = p->vram + ((p->bgLayer[2].tilemapAdr + 32) & 0x7fe0);
  int vale = camada ? 0x4000 : 0x2000;
  if (coluna >= 1 && coluna <= 32) return t[coluna - 1] & vale ? t[coluna - 1] & 0x3ff : -1;
  if (!(t[0] & vale) || !(t[31] & vale)) return -1;
  int a = t[0] & 0x3ff, d = ((t[31] - t[0] + 512) & 0x3ff) - 512;
  return (a + (int)floor(d * (coluna - 1) / 31.0 + 0.5)) & 0x3ff;
}

/* O bloco de 8 x 8 no ponto (lx, ly) do mapa de video. Algumas magias usam blocos de 16 x 16, feitos de quatro destes. */
static uint16_t bloco_em(const Ppu* p, const BgLayer* b, int lx, int ly) {
  int g = b->bigTiles ? 4 : 3, e = b->tilemapAdr + ((ly >> g & 31) << 5 | (lx >> g & 31));
  if (lx >> g & 32 && b->tilemapWider) e += 0x400;
  if (ly >> g & 32 && b->tilemapHigher) e += b->tilemapWider ? 0x800 : 0x400;
  uint16_t c = p->vram[e & 0x7fff];
  if (!b->bigTiles) return c;
  int n = (c & 0x3ff) + (!(lx & 8) != !(c & 0x4000)) + (!(ly & 8) != !(c & 0x8000)) * 16;
  return (uint16_t)((c & 0xfc00) | (n & 0x3ff));
}

static void tira_fundo(const Ppu* p, const Lados* l, int i, int y, int x0, Tira* t) {
  const BgLayer* b = &p->bgLayer[i];
  static const uint16_t casa[3] = { 0x4800, 0x5000, 0x5800 };
  bool mapa = l->parte == CAMPO && i < 3 && (b->tilemapAdr & ~0x400) == casa[i];
  int bits = bitDepthsPerMode[p->mode][i], m = b->mosaicEnabled ? p->mosaicSize : 1;
  if (m > 1) y -= (y - p->mosaicStartLine) % m;
  int h = b->hScroll, v = b->vScroll;
  if (mapa) { /* completa os 10 bits do registrador com a posicao conhecida */
    h = l->h[i] + ((h - l->h[i] + 512) & 1023) - 512;
    v = l->v[i] + ((v - l->v[i] + 512) & 1023) - 512;
  }
  int ly = y + v, reto = ly, visto = 1 << 30;
  uint16_t c = 0, a = 0, o = 0;
  for (int k = 0; k < LARGO_L; k++) {
    int x = x0 + k;
    if (m > 1) x -= resto(x, m);
    int lx = x + h;
    if (lx >> 3 != visto) {
      visto = lx >> 3;
      if (p->mode == 2) { int o2 = inclina(p, i, visto - (h >> 3)); ly = o2 < 0 ? reto : y + o2; }
      if (mapa) c = celula(p->snes->ram, l->grade, i, lx, ly);
      else {
        c = bloco_em(p, b, lx, ly);
      }
      int e = b->tileAdr + (c & 0x3ff) * 4 * bits + (c & 0x8000 ? 7 - (ly & 7) : ly & 7);
      a = p->vram[e & 0x7fff];
      o = bits == 4 ? p->vram[(e + 8) & 0x7fff] : 0;
    }
    int s = c & 0x4000 ? lx & 7 : 7 - (lx & 7), px = (a >> s & 1) | (a >> (8 + s) & 1) << 1 | (o >> s & 1) << 2 | (o >> (8 + s) & 1) << 3;
    t->cor[k] = (uint16_t)(px ? ((c >> 10 & 7) << bits) + px : 0);
    t->prio[k] = c >> 13 & 1;
  }
}

static void tira_modo7(const Ppu* p, int x0, Tira* t) { /* m7startX e m7startY ja sao os da linha */
  for (int k = 0; k < LARGO_L; k++) {
    int x = x0 + k;
    if (p->m7xFlip) x = 255 - x;
    int u = (p->m7startX + p->m7matrix[0] * x) >> 8, v = (p->m7startY + p->m7matrix[2] * x) >> 8;
    bool fora = p->m7largeField && (u < 0 || u >= 1024 || v < 0 || v >= 1024);
    u &= 1023; v &= 1023;
    int c = fora ? 0 : p->vram[(v >> 3) * 128 + (u >> 3)] & 255;
    t->cor[k] = fora && !p->m7charFill ? 0 : p->vram[c * 64 + (v & 7) * 8 + (u & 7)] >> 8;
    t->prio[k] = 0;
  }
}

/* desenha os sprites de uma lista nesta linha; o x de 9 bits passa um pouco da direita */
static void tira_sprite(const Ppu* p, const uint16_t* oam, const uint8_t* alto, int desvio, int i, int y, int x0, int n, uint16_t* cor, uint8_t* prio) {
  uint8_t row = (uint8_t)(y - (oam[2 * i] >> 8));
  int bits = alto[i >> 2] >> (i & 3) * 2, lado = spriteSizes[p->objSize][bits >> 1 & 1];
  if (row >= lado) return;
  int x = (oam[2 * i] & 255) | (bits & 1) << 8, c = oam[2 * i + 1];
  if (x >= 384) x -= 512;
  x += desvio - x0;
  if (x <= -lado || x >= n) return;
  if (c & 0x8000) row = (uint8_t)(lado - 1 - row);
  int base = c & 0x100 ? p->objTileAdr2 : p->objTileAdr1;
  for (int k = 0; k < lado; k++) {
    if (x + k < 0 || x + k >= n) continue;
    int u = c & 0x4000 ? lado - 1 - k : k, bloco = (((c >> 4 & 15) + row / 8) << 4 & 0xf0) | (((c & 15) + u / 8) & 15), s = 7 - (u & 7);
    uint16_t a = p->vram[(base + bloco * 16 + (row & 7)) & 0x7fff], b = p->vram[(base + bloco * 16 + 8 + (row & 7)) & 0x7fff];
    int px = (a >> s & 1) | (a >> (8 + s) & 1) << 1 | (b >> s & 1) << 2 | (b >> (8 + s) & 1) << 3;
    if (!px) continue;
    cor[x + k] = (uint16_t)(0x80 + 16 * (c >> 9 & 7) + px);
    prio[x + k] = c >> 12 & 3;
  }
}

/* No voo, a nevoa do horizonte sao fileiras de 15 sprites iguais, de ponta a ponta. A fileira continua dos dois lados,
 * com a mesma inclinacao. */
static void continua_nevoa(const Ppu* p, int i, int y, int x0, Tira* t) {
  const uint16_t* a = p->oam + 2 * i;
  if (i > 113) return;
  for (int k = 0; k < 15; k++) if ((a[2 * k] & 255) != 8 + 16 * k || (p->highOam[(i + k) >> 2] >> ((i + k) & 3) * 2 & 3) != 2) return;
  int y0 = a[0] >> 8, d = (int8_t)((a[28] >> 8) - y0);
  for (int k = -LARGO_LADO / 16; k < 15 + LARGO_LADO / 16; k++) {
    if (k == 0) k = 15;
    int e = k < 0 ? 0 : 14, yk = y0 + (int)floor(d * k / 14.0 + 0.5);
    uint16_t um[2] = { (uint16_t)((yk & 255) << 8 | 8), a[2 * e + 1] };
    uint8_t alto = 2;
    tira_sprite(p, um, &alto, 16 * k, 0, y, x0, LARGO_L, t->cor, t->prio);
  }
}

/* uma janela que cobre a tela de ponta a ponta cobre tambem os lados */
static void borda(int* e, int* d) { if (*e <= 8 && *d >= 0xf7) { *e = -9999; *d = 9999; } }

static bool na_janela(const WindowLayer* w, int x, const int* j) {
  bool a = (x >= j[0] && x <= j[1]) != w->window1inversed, b = (x >= j[2] && x <= j[3]) != w->window2inversed;
  if (!w->window1enabled) return w->window2enabled && b;
  if (!w->window2enabled) return a;
  switch (w->maskLogic) { case 0: return a || b; case 1: return a && b; case 2: return a != b; }
  return a == b;
}

static int ponto(const Ppu* p, int k, int modo, const bool* corta, const Tira* t, bool sub, int* r, int* g, int* b) {
  int camada = 5, px = 0;
  for (int i = 0; i < layerCountPerMode[modo] && !px; i++) {
    int c = layersPerMode[modo][i];
    const Layer* l = &p->layer[c];
    if (sub ? !l->subScreenEnabled || (l->subScreenWindowed && corta[c]) : !l->mainScreenEnabled || (l->mainScreenWindowed && corta[c])) continue;
    if (t[c].prio[k] == prioritysPerMode[modo][i] && t[c].cor[k]) { px = t[c].cor[k]; camada = c; }
  }
  int cor = p->cgram[px & 255];
  *r = cor & 31; *g = cor >> 5 & 31; *b = cor >> 10 & 31;
  return camada == 4 && px < 0xc0 ? 6 : camada;
}

/* a cor final de um ponto: a camada que vence, cortada pelas janelas, mais a soma com a outra tela */
static uint32_t tinta(const Ppu* p, int k, int modo, const bool* corta, const Tira* t, uint32_t luz) {
  int r, g, b, r2, g2, b2, c = ponto(p, k, modo, corta, t, false, &r, &g, &b);
  bool meia = p->halfColor;
  if (p->clipMode == 3 || (p->clipMode == 2 && corta[5]) || (p->clipMode == 1 && !corta[5])) { if (p->clipMode < 3) meia = false; r = g = b = 0; }
  if (c < 6 && p->mathEnabled[c] && !(p->preventMathMode == 3 || (p->preventMathMode == 2 && corta[5]) || (p->preventMathMode == 1 && !corta[5]))) {
    int c2 = p->addSubscreen ? ponto(p, k, modo, corta, t, true, &r2, &g2, &b2) : 5, z = p->subtractColor ? -1 : 1;
    if (c2 == 5) { r2 = p->fixedColorR; g2 = p->fixedColorG; b2 = p->fixedColorB; }
    r += z * r2; g += z * g2; b += z * b2;
    if (meia && (c2 != 5 || !p->addSubscreen)) { r >>= 1; g >>= 1; b >>= 1; }
    r = prende(r, 0, 31); g = prende(g, 0, 31); b = prende(b, 0, 31);
  }
  return 0xff000000u | (((uint32_t)(r << 3 | r >> 2) * luz) >> 16) << 16 | (((uint32_t)(g << 3 | g >> 2) * luz) >> 16) << 8 | ((uint32_t)(b << 3 | b >> 2) * luz) >> 16;
}

static uint32_t refeito[LARGO_L];           /* o meio, so para conferir */

static void desenha_linha(const Ppu* p, const Lados* l, int linha, int x0, bool confere, uint32_t* s) {
  static Tira t[5];
  int modo = p->mode == 1 && p->bg3priority ? 8 : p->mode;
  bool usa[5];
  for (int i = 0; i < 5; i++) usa[i] = p->layer[i].mainScreenEnabled || p->layer[i].subScreenEnabled;
  for (int i = 0; i < 3; i++) if (usa[i] && bitDepthsPerMode[p->mode][i] != 5 && !(p->mode == 2 && i == 2)) { if (p->mode == 7) tira_modo7(p, x0, &t[i]); else tira_fundo(p, l, i, linha, x0, &t[i]); }
  memset(t[4].cor, 0, sizeof t[4].cor);
  if (usa[4]) for (int i = 127; i >= 0; i--) {
    if (l->parte == CAMPO) for (int k = 0; k < 2; k++) tira_sprite(p, l->fora[k].oam, l->fora[k].alto, l->fora[k].desvio, i, linha - 1, x0, LARGO_L, t[4].cor, t[4].prio);
    if (l->parte == MUNDO) continua_nevoa(p, i, linha - 1, x0, &t[4]);
    tira_sprite(p, p->oam, p->highOam, 0, i, linha - 1, x0, LARGO_L, t[4].cor, t[4].prio);
  }
  int j[4] = { p->window1left, p->window1right, p->window2left, p->window2right };
  int f = linha - 8;
  /* so quando a janela 2 desta linha e mesmo a da luz */
  if (l->luz && f >= 0 && f < LUZES && prende(l->luz_e[f], 0, 255) == j[2] && prende(l->luz_d[f], 0, 255) == j[3]) { j[2] = l->luz_e[f]; j[3] = l->luz_d[f]; }
  borda(&j[0], &j[1]); borda(&j[2], &j[3]);
  uint32_t luz = bright_lut[p->brightness & 15];
  for (int k = 0; k < LARGO_L; k++) {
    int x = x0 + k;
    if (x >= 8 && x < 248 && !confere) { k += 247 - x; continue; }
    bool lado = x < 8 || x >= 248;
    if (lado && (x < l->mapa_e || x >= l->mapa_d)) { s[k] = 0xff000000u; continue; }
    bool corta[6];
    for (int i = 0; i < 6; i++) corta[i] = na_janela(&p->windowLayer[i], x, j);
    uint32_t cor = tinta(p, k, modo, corta, t, luz);
    if (lado) s[k] = cor; else refeito[k] = cor;
  }
}

static void livre_poe(const Livre* v, Ppu* p) {
  memcpy(p->bgLayer, v->fundo, sizeof v->fundo); memcpy(p->layer, v->camada, sizeof v->camada);
  memcpy(p->windowLayer, v->corte, sizeof v->corte); memcpy(p->mathEnabled, v->conta, sizeof v->conta);
  p->window1left = v->j[0]; p->window1right = v->j[1]; p->window2left = v->j[2]; p->window2right = v->j[3];
  p->clipMode = v->clip; p->preventMathMode = v->evita; p->mode = v->modo; p->bg3priority = v->bg3;
  p->fixedColorR = v->cor[0]; p->fixedColorG = v->cor[1]; p->fixedColorB = v->cor[2];
  p->addSubscreen = v->soma; p->subtractColor = v->menos; p->halfColor = v->meia;
}

/* Chamada depois de o emulador desenhar a mesma linha; meio = o que ele desenhou, ou NULL. */
static void largo_linha(Ppu* p, int linha, const uint32_t* meio) {
  static uint8_t antes[TAM_ESTADO];
  Lados* l = lados_de(p->snes, false);
  if (!l || !l->parte || linha < 1 || linha > TELA_A) return;
  if (l->parte == CAMPO && linha_livre(p, linha)) livre_guarda(&l->livre, p);
  if (!l->lado && !largo_confere) return;
  uint32_t* s = l->px[linha - 1];
  int x0 = 8 - LARGO_LADO + l->desvio;
  if (p->forcedBlank || (p->mode != 1 && p->mode != 2 && p->mode != 7)) { for (int k = 0; k < LARGO_L; k++) s[k] = 0xff000000u; return; }
  bool janela = l->parte == CAMPO && linha_com_janela(p);
  if (janela && l->livre.tem) { /* a janela de conversa tem o tamanho original; dos lados dela, a cena continua */
    memcpy(antes, (uint8_t*)p + INICIO_ESTADO, TAM_ESTADO);
    livre_poe(&l->livre, p);
    desenha_linha(p, l, linha, x0, false, s);
    memcpy((uint8_t*)p + INICIO_ESTADO, antes, TAM_ESTADO);
    return;
  }
  desenha_linha(p, l, linha, x0, largo_confere, s);
  if (!largo_confere || janela) return;
  for (int x = 8; x < 248; x++) { largo_pontos++; largo_erros += ((refeito[x - x0] ^ meio[2 * x + 1]) & 0xffffff) != 0; }
}

void largo_estreito(Quadro* q, const uint32_t* o) {
  q->lado = 0;
  for (int y = 0; y < TELA_A; y++) memcpy(q->px[y] + LARGO_LADO - 8, o + y * TELA_L, TELA_L * 4);
}

void largo_centro(const Quadro* q, uint32_t* d) {
  for (int y = 0; y < TELA_A; y++) memcpy(d + y * TELA_L, q->px[y] + LARGO_LADO - 8, TELA_L * 4);
}

void largo_pega(const Snes* s, Quadro* q, const uint32_t* meio) {
  const Lados* l = lados_de(s, false);
  if (!l || !l->parte || !l->lado) { largo_estreito(q, meio); return; }
  q->lado = l->lado;
  memcpy(q->px, l->px, sizeof q->px);
  int k = LARGO_LADO - l->desvio;           /* onde fica a coluna 8 da tela original */
  for (int y = 0; y < TELA_A; y++) memcpy(q->px[y] + k, meio + y * TELA_L + 8, LARGO_MEIO * 4);
}
