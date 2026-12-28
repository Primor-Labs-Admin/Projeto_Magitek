/* e aqui que o processador passa mais tempo: neste arquivo, varias colunas de cada vez */
#ifdef __GNUC__
#pragma GCC optimize("O3")
#endif
#include "video.h"

#include <math.h>
#include <string.h>

/* ---- registradores ---- */
void video_liga(Video* v) {
  memset(v, 0, sizeof *v);
  v->vram_passo = 1;
  v->mosaico = v->mosaico_linha = 1;
  v->apagado = true;
}

void video_apaga(Video* v) {
  if (v->apagado) return;
  v->lista_em = v->lista_pedida; v->lista_no_fim = v->lista_no_fim_pedida; v->lista_segunda = false;
}

/* o endereco com os bits dos blocos trocados de lugar, para escrever desenhos em fila */
static uint16_t vram_onde(const Video* v) {
  uint16_t a = v->vram_em;
  if (!v->vram_dobra) return a & 0x7fff;
  int k = 4 + v->vram_dobra; /* 5, 6 ou 7 bits de coluna acima dos 3 de linha */
  uint16_t baixo = a & ((1 << (k + 3)) - 1);
  return (uint16_t)((a - baixo) | baixo >> k | (baixo & ((1 << k) - 1)) << 3) & 0x7fff;
}

static void lista_poe(Video* v, uint8_t x) {
  if (v->lista_no_fim) {
    v->lista_alta[(v->lista_em & 15) << 1 | v->lista_segunda] = x;
    if (v->lista_segunda && !++v->lista_em) v->lista_no_fim = false;
  } else if (!v->lista_segunda) v->lista_antes = x;
  else {
    v->lista[v->lista_em] = (uint16_t)(x << 8 | v->lista_antes);
    if (!++v->lista_em) v->lista_no_fim = true;
  }
  v->lista_segunda = !v->lista_segunda;
}

void video_escreve(Video* v, uint8_t reg, uint8_t x, int linha, bool livre) {
  switch (reg) {
    case 0x00: v->brilho = x & 15; v->apagado = x & 0x80; break;
    case 0x01: v->tamanho = x >> 5; v->figuras[0] = (uint16_t)((x & 7) << 13); v->figuras[1] = (uint16_t)(v->figuras[0] + (((x >> 3 & 3) + 1) << 12)); break;
    case 0x02: v->lista_em = v->lista_pedida = x; v->lista_no_fim = v->lista_no_fim_pedida; v->lista_segunda = false; break;
    case 0x03: v->lista_gira = x & 0x80; v->lista_no_fim = v->lista_no_fim_pedida = x & 1; v->lista_em = v->lista_pedida; v->lista_segunda = false; break;
    case 0x04: lista_poe(v, x); break;
    case 0x05: v->modo = x & 7; v->terceira_na_frente = x & 8; for (int i = 0; i < 4; i++) v->fundo[i].grande = x >> (4 + i) & 1; break;
    case 0x06: for (int i = 0; i < 4; i++) v->fundo[i].mosaico = x >> i & 1; v->mosaico = (uint8_t)((x >> 4) + 1); v->mosaico_linha = (uint8_t)linha; break;
    case 0x07: case 0x08: case 0x09: case 0x0a: { Fundo* f = &v->fundo[reg - 7]; f->largo = x & 1; f->alto = x & 2; f->mapa = (uint16_t)((x & 0xfc) << 8); break; }
    case 0x0b: case 0x0c: { Fundo* f = &v->fundo[(reg - 0x0b) * 2]; f[0].letras = (uint16_t)((x & 15) << 12); f[1].letras = (uint16_t)((x & 0xf0) << 8); break; }
    case 0x0d: case 0x0e: v->giro[reg - 0x0d + 6] = (int16_t)((x << 8 | v->giro_antes) & 0x1fff); v->giro_antes = x; /* o mesmo registrador rola o primeiro fundo */ /* fall through */
    case 0x0f: case 0x10: case 0x11: case 0x12: case 0x13: case 0x14: {
      Fundo* f = &v->fundo[(reg - 0x0d) / 2];
      uint8_t* a = v->rolagem_antes;
      if (reg & 1) { f->h = (uint16_t)((x << 8 | (a[0] & 0xf8) | (a[1] & 7)) & 0x3ff); a[1] = x; } else f->v = (uint16_t)((x << 8 | a[0]) & 0x3ff);
      a[0] = x;
      break;
    }
    case 0x15: v->vram_passo = x & 2 ? 128 : x & 1 ? 32 : 1; v->vram_dobra = x >> 2 & 3; v->vram_no_alto = x & 0x80; break;
    case 0x16: case 0x17: v->vram_em = (uint16_t)(reg == 0x16 ? (v->vram_em & 0xff00) | x : (v->vram_em & 0xff) | x << 8); v->vram_lida = v->vram[vram_onde(v)]; break;
    case 0x18: case 0x19: {
      uint16_t* m = &v->vram[vram_onde(v)];
      if (livre || v->apagado) *m = (uint16_t)(reg == 0x18 ? (*m & 0xff00) | x : (*m & 0xff) | x << 8);
      if (v->vram_no_alto == (reg == 0x19)) v->vram_em += v->vram_passo;
      break;
    }
    case 0x1a: v->giro_grande = x & 0x80; v->giro_enche = x & 0x40; v->giro_v = x & 2; v->giro_h = x & 1; break;
    case 0x1b: case 0x1c: case 0x1d: case 0x1e: case 0x1f: case 0x20: {
      int n = x << 8 | v->giro_antes;
      v->giro[reg - 0x1b] = (int16_t)(reg >= 0x1f ? n & 0x1fff : n);
      v->giro_antes = x;
      break;
    }
    case 0x21: v->cor_em = x; v->cor_segunda = false; break;
    case 0x22: if (v->cor_segunda) v->cores[v->cor_em++] = (uint16_t)(x << 8 | v->cor_antes); else v->cor_antes = x; v->cor_segunda = !v->cor_segunda; break;
    case 0x23: case 0x24: case 0x25: v->corte[(reg - 0x23) * 2] = x & 15; v->corte[(reg - 0x23) * 2 + 1] = x >> 4; break;
    case 0x26: case 0x27: case 0x28: case 0x29: v->janela[reg - 0x26] = x; break;
    case 0x2a: for (int i = 0; i < 4; i++) v->logica[i] = x >> 2 * i & 3; break;
    case 0x2b: v->logica[4] = x & 3; v->logica[5] = x >> 2 & 3; break;
    case 0x2c: v->tela = x & 31; break;
    case 0x2d: v->outra = x & 31; break;
    case 0x2e: v->corta_tela = x & 31; break;
    case 0x2f: v->corta_outra = x & 31; break;
    case 0x30: v->extra[1] = x & 1; v->soma_tela = x & 2; v->nao_soma = x >> 4 & 3; v->apaga = x >> 6; break;
    case 0x31: v->tira = x & 0x80; v->meia = x & 0x40; v->soma = x & 63; break;
    case 0x32: for (int i = 0; i < 3; i++) if (x >> (5 + i) & 1) v->cor_fixa[i] = x & 31; break;
    case 0x33: v->extra[0] = x; break;
  }
}

uint8_t video_le(Video* v, uint8_t reg) {
  if (reg == 0x3b) {
    uint16_t cor = v->cores[v->cor_em];
    v->cor_segunda = !v->cor_segunda;
    if (v->cor_segunda) return (uint8_t)cor;
    v->cor_em++;
    return (uint8_t)((cor >> 8 & 0x7f) | (cor & 0x80)); /* o ultimo bit nao existe: fica o que passou por ali antes */
  }
  if (reg != 0x39 && reg != 0x3a) return 0;
  uint8_t x = (uint8_t)(reg == 0x3a ? v->vram_lida >> 8 : v->vram_lida); /* o que foi buscado antes; agora busca o proximo */
  if (v->vram_no_alto == (reg == 0x3a)) { v->vram_lida = v->vram[vram_onde(v)]; v->vram_em += v->vram_passo; }
  return x;
}

/* ---- uma camada ---- */
int video_bits(const Video* v, int camada) {
  switch (v->modo) { case 1: return camada < 2 ? 4 : camada == 2 ? 2 : 0; case 2: return camada < 2 ? 4 : 0; case 7: return camada ? 0 : 8; }
  return 0;
}

uint16_t video_bloco(const Video* v, const Fundo* f, int x, int y) {
  int g = f->grande ? 4 : 3, e = f->mapa + ((y >> g & 31) << 5 | (x >> g & 31));
  if (x >> g & 32 && f->largo) e += 0x400;
  if (y >> g & 32 && f->alto) e += f->largo ? 0x800 : 0x400;
  uint16_t c = v->vram[e & 0x7fff];
  if (!f->grande) return c;
  int n = (c & 0x3ff) + (!(x & 8) != !(c & 0x4000)) + (!(y & 8) != !(c & 0x8000)) * 16;
  return (uint16_t)((c & 0xfc00) | (n & 0x3ff));
}

static int resto(int a, int b) { int r = a % b; return r < 0 ? r + b : r; }

/* No voo, o ceu usa o modo 2: a terceira camada guarda quanto cada coluna de 8 sobe ou desce, e e assim que o horizonte
 * inclina. A tabela so tem as colunas da tela; para fora dela, a reta continua. Devolve o valor, ou -1 se nao ha.
 * (O console tambem pode mexer cada coluna para os lados; o jogo nao faz isso.) */
static int inclina(const Video* v, int camada, int coluna) {
  const Fundo* f = &v->fundo[2];
  int vale = camada ? 0x4000 : 0x2000;
  if (coluna >= 1 && coluna <= 32) {
    int t = video_bloco(v, f, (coluna - 1) * 8 + f->h, f->v + 8);
    return t & vale ? t & 0x3ff : -1;
  }
  int a = video_bloco(v, f, f->h, f->v + 8), b = video_bloco(v, f, 31 * 8 + f->h, f->v + 8);
  if (!(a & vale) || !(b & vale)) return -1;
  a &= 0x3ff;
  int d = ((b - a + 512) & 0x3ff) - 512;
  return (a + (int)floor(d * (coluna - 1) / 31.0 + 0.5)) & 0x3ff;
}

/* quatro planos de um bit viram um numero por ponto: aqui, os 8 pontos de uma vez */
static uint64_t abre_bits(uint8_t b) { /* bit 7 no primeiro byte */
  uint64_t r = 0;
  for (int i = 0; i < 8; i++) r |= (uint64_t)(b >> (7 - i) & 1) << 8 * i;
  return r;
}
static uint64_t planos[256];
static void prepara_planos(void) { if (!planos[255]) for (int i = 0; i < 256; i++) planos[i] = abre_bits((uint8_t)i); }
static uint64_t oito(uint16_t a, uint16_t b, bool vira) {
  uint64_t p = planos[a & 255] | planos[a >> 8] << 1 | planos[b & 255] << 2 | planos[b >> 8] << 3;
  if (!vira) return p;
  p = (p & 0x00ff00ff00ff00ffull) << 8 | (p >> 8 & 0x00ff00ff00ff00ffull);
  p = (p & 0x0000ffff0000ffffull) << 16 | (p >> 16 & 0x0000ffff0000ffffull);
  return p << 32 | p >> 32;
}

void video_fundo(const Video* v, int camada, int y, int x0, int n, int h, int rv, DeOnde de_onde, const void* quem, Faixa* s) {
  const Fundo* f = &v->fundo[camada];
  int bits = video_bits(v, camada), m = f->mosaico ? v->mosaico : 1, visto = 1 << 30;
  uint64_t pontos = 0;
  int paleta = 0;
  uint8_t prio = 0;
  prepara_planos();
  if (m > 1) y -= resto(y - v->mosaico_linha, m);
  for (int k = 0; k < n; k++) {
    int x = x0 + k;
    if (m > 1) x -= resto(x, m);
    int lx = x + h;
    if (lx >> 3 != visto) {
      int ly = y + rv;
      visto = lx >> 3;
      if (v->modo == 2) { int o = inclina(v, camada, visto - (h >> 3)); if (o >= 0) ly = y + o; }
      uint16_t c = de_onde ? de_onde(quem, camada, lx, ly) : video_bloco(v, f, lx, ly);
      int e = f->letras + (c & 0x3ff) * 4 * bits + (c & 0x8000 ? 7 - (ly & 7) : ly & 7);
      pontos = oito(v->vram[e & 0x7fff], bits == 4 ? v->vram[(e + 8) & 0x7fff] : 0, c & 0x4000);
      paleta = (c >> 10 & 7) << bits;
      prio = c >> 13 & 1;
    }
    int p = (int)(pontos >> 8 * (lx & 7)) & 15;
    s->cor[k] = (uint16_t)(p ? paleta + p : 0);
    s->prio[k] = prio;
  }
}

static int sinal13(int n) { return (n & 0x1fff) - ((n & 0x1000) << 1); }

/* O chao do modo 7: uma folha de 1024 x 1024 vista por uma matriz; a, b, c e d vem em 1/256. */
void video_giro(const Video* v, int y, int x0, int n, Faixa* s) {
  const int16_t* g = v->giro;
  int cx = sinal13(g[4]), cy = sinal13(g[5]), dh = sinal13(g[6]) - cx, dv = sinal13(g[7]) - cy;
  int m = v->fundo[0].mosaico ? v->mosaico : 1;
  if (m > 1) y -= resto(y - v->mosaico_linha, m);
  /* o console so faz esta conta com 10 bits e o sinal */
  dh = dh & 0x2000 ? dh | ~1023 : dh & 1023;
  dv = dv & 0x2000 ? dv | ~1023 : dv & 1023;
  y = (v->giro_v ? 255 - y : y) & 255;
  int u0 = (g[0] * dh & ~63) + (g[1] * y & ~63) + (g[1] * dv & ~63) + cx * 256;
  int w0 = (g[2] * dh & ~63) + (g[3] * y & ~63) + (g[3] * dv & ~63) + cy * 256;
  for (int k = 0; k < n; k++) {
    int x = x0 + k;
    if (m > 1) x -= resto(x, m);
    if (v->giro_h) x = 255 - x;
    int a = (u0 + g[0] * x) >> 8, b = (w0 + g[2] * x) >> 8;
    bool fora = v->giro_grande && ((a | b) & ~1023);
    a &= 1023; b &= 1023;
    int c = fora ? 0 : v->vram[(b >> 3) * 128 + (a >> 3)] & 255;
    s->cor[k] = fora && !v->giro_enche ? 0 : v->vram[c * 64 + (b & 7) * 8 + (a & 7)] >> 8;
    s->prio[k] = 0;
  }
}

/* ---- as figuras ---- */
int video_lado(const Video* v, const uint8_t* alta, int i) {
  static const uint8_t lados[8][2] = { { 8, 16 }, { 8, 32 }, { 8, 64 }, { 16, 32 }, { 16, 64 }, { 32, 64 }, { 16, 32 }, { 16, 32 } };
  return lados[v->tamanho][alta[i >> 2] >> ((i & 3) * 2 + 1) & 1];
}

/* um pedaco de 8 pontos de uma figura, na coluna `x` da faixa */
static void pedaco(const Video* v, uint16_t c, int row, int coluna, int x, int n, Faixa* s) {
  int bloco = (((c >> 4 & 15) + row / 8) << 4 & 0xf0) | (((c & 15) + coluna) & 15), e = v->figuras[c >> 8 & 1] + bloco * 16 + (row & 7);
  uint64_t p = oito(v->vram[e & 0x7fff], v->vram[(e + 8) & 0x7fff], c & 0x4000);
  for (int k = 0; p; k++, p >>= 8) if (p & 15 && x + k >= 0 && x + k < n) {
    s->cor[x + k] = (uint16_t)(0x80 + 16 * (c >> 9 & 7) + (p & 15));
    s->prio[x + k] = c >> 12 & 3;
  }
}

void video_figura(const Video* v, const uint16_t* lista, const uint8_t* alta, int desvio, int i, int y, int x0, int n, Faixa* s) {
  int lado = video_lado(v, alta, i), row = (y - (lista[2 * i] >> 8)) & 255;
  if (row >= lado) return;
  int x = (lista[2 * i] & 255) | (alta[i >> 2] >> (i & 3) * 2 & 1) << 8;
  uint16_t c = lista[2 * i + 1];
  if (x >= 384) x -= 512; /* o x de 9 bits passa um pouco da direita */
  x += desvio - x0;
  if (x <= -lado || x >= n) return;
  if (c & 0x8000) row = lado - 1 - row;
  prepara_planos();
  for (int k = 0; k < lado; k += 8) if (x + k > -8 && x + k < n) pedaco(v, c, row, (c & 0x4000 ? lado - 8 - k : k) / 8, x + k, n, s);
}

/* As 256 colunas com os limites do console: das primeiras 32 figuras da linha, os ultimos 34 pedacos. */
static void figuras(const Video* v, int y, Faixa* s) {
  uint8_t acha[32];
  int n = 0, pedacos = 0, i = v->lista_gira ? v->lista_em >> 1 : 0;
  memset(s->cor, 0, TELA_L * sizeof *s->cor);
  prepara_planos();
  for (int k = 0; k < 128 && n < 32; k++, i = (i + 1) & 127) {
    int lado = video_lado(v, v->lista_alta, i);
    if (((y - (v->lista[2 * i] >> 8)) & 255) >= lado) continue;
    int x = (v->lista[2 * i] & 255) - (v->lista_alta[i >> 2] >> (i & 3) * 2 & 1) * 256;
    if (x > -lado || x == -256) acha[n++] = (uint8_t)i;
  }
  while (n--) {
    i = acha[n];
    uint16_t c = v->lista[2 * i + 1];
    int lado = video_lado(v, v->lista_alta, i), row = (y - (v->lista[2 * i] >> 8)) & 255;
    int x = (v->lista[2 * i] & 255) - (v->lista_alta[i >> 2] >> (i & 3) * 2 & 1) * 256;
    if (c & 0x8000) row = lado - 1 - row;
    for (int k = 0; k < lado; k += 8) {
      if (x <= -lado || x + k <= -8 || x + k >= TELA_L) continue;
      if (++pedacos > 34) return;
      pedaco(v, c, row, (c & 0x4000 ? lado - 8 - k : k) / 8, x + k, TELA_L, s);
    }
  }
}

/* ---- as camadas juntas ---- */
/* Da frente para tras: camada e prioridade. As figuras tem quatro, os fundos duas. */
typedef struct { uint8_t camada, prio; } Lugar;
static const Lugar* ordem(const Video* v, int* n) {
  static const Lugar um[10] = { {4,3}, {0,1}, {1,1}, {4,2}, {0,0}, {1,0}, {4,1}, {2,1}, {4,0}, {2,0} };
  static const Lugar um_com_terceira[10] = { {2,1}, {4,3}, {0,1}, {1,1}, {4,2}, {0,0}, {1,0}, {4,1}, {4,0}, {2,0} };
  static const Lugar dois[8] = { {4,3}, {0,1}, {4,2}, {1,1}, {4,1}, {0,0}, {4,0}, {1,0} };
  static const Lugar sete[5] = { {4,3}, {4,2}, {4,1}, {0,0}, {4,0} };
  if (v->modo == 1) { *n = 10; return v->terceira_na_frente ? um_com_terceira : um; }
  if (v->modo == 2) { *n = 8; return dois; }
  *n = v->modo == 7 ? 5 : 0;
  return sete;
}

static void na_janela(const Video* v, int camada, int x0, int n, const int* j, uint8_t bit, uint8_t* s) {
  uint8_t c = v->corte[camada];
  if (!(c & 10)) return;
  for (int k = 0; k < n; k++) {
    int x = x0 + k;
    bool a = (x >= j[0] && x <= j[1]) != (c & 1), b = (x >= j[2] && x <= j[3]) != (c >> 2 & 1), d;
    if (!(c & 8)) d = a; else if (!(c & 2)) d = b;
    else switch (v->logica[camada]) { case 0: d = a || b; break; case 1: d = a && b; break; case 2: d = a != b; break; default: d = a == b; }
    if (d) s[k] |= bit;
  }
}

/* Por coluna, a camada da frente. Os bits de baixo sao a cor; os de cima, a camada. */
static void frente(const Video* v, const Faixa* f, int n, uint8_t mostra, uint8_t corta, const uint8_t* restrict janela, uint16_t* restrict s) {
  int lugares;
  const Lugar* o = ordem(v, &lugares);
  for (int k = 0; k < n; k++) s[k] = C_ATRAS << 8;
  while (lugares--) { /* de tras para a frente: quem vem depois cobre */
    int c = o[lugares].camada, prio = o[lugares].prio;
    if (!(mostra >> c & 1)) continue;
    const Faixa* restrict q = &f[c];
    uint8_t bit = corta & 1 << c;
    const uint16_t dela = (uint16_t)(c << 8);
    /* escreve sempre, para o compilador fazer varias colunas por vez */
    if (!bit) for (int k = 0; k < n; k++) s[k] = (q->cor[k] != 0) & (q->prio[k] == prio) ? q->cor[k] | dela : s[k];
    else for (int k = 0; k < n; k++) s[k] = (q->cor[k] != 0) & (q->prio[k] == prio) & !(janela[k] & bit) ? q->cor[k] | dela : s[k];
  }
}

/* As tres partes de uma cor de 15 bits de uma vez: o bit logo acima de cada parte guarda o que passou de 31, ou de 0. */
static unsigned junta_cor(unsigned a, unsigned b) {
  unsigned s = a + b, passou = (s - ((a ^ b) & 0x0421)) & 0x8420;
  return (s - passou) | (passou - (passou >> 5));
}
static unsigned media_cor(unsigned a, unsigned b) { return (a + b - ((a ^ b) & 0x0421)) >> 1; }
static unsigned tira_cor(unsigned a, unsigned b) {
  unsigned s = a - b + 0x8420, sobrou = (s - ((a ^ b) & 0x8420)) & 0x8420;
  return (s - sobrou) & (sobrou - (sobrou >> 5));
}

void video_mistura(const Video* v, const Faixa* f, int x0, int n, const int j[4], uint32_t* argb, uint8_t* quem) {
  static const bool nas[4][2] = { { false, false }, { true, false }, { false, true }, { true, true } }; /* [regra][dentro da janela] */
  uint8_t janela[FAIXA_L];
  uint16_t a[FAIXA_L], b[FAIXA_L];
  uint32_t luz = (uint32_t)v->brilho * 0x10000 / 15, claro[3][32];
  for (int i = 0; i < 32; i++) {
    uint32_t c = (uint32_t)(i << 3 | i >> 2) * luz >> 16;
    claro[0][i] = 0xff000000u | c << 16; claro[1][i] = c << 8; claro[2][i] = c;
  }
  memset(janela, 0, (size_t)n);
  for (int i = 0; i < 6; i++) if (i != 3) na_janela(v, i, x0, n, j, (uint8_t)(1 << i), janela);
  frente(v, f, n, v->tela, v->corta_tela, janela, a);
  bool duas = v->soma && v->soma_tela && v->nao_soma != 3;
  if (duas) frente(v, f, n, v->outra, v->corta_outra, janela, b);
  const unsigned fixa = (unsigned)(v->cor_fixa[0] | v->cor_fixa[1] << 5 | v->cor_fixa[2] << 10);
  bool soma[2][8]; /* [dentro da janela][camada] */
  for (int d = 0; d < 2; d++) for (int i = 0; i < 8; i++) soma[d][i] = i < 6 && v->soma >> i & 1 && !nas[v->nao_soma][d];
  for (int k = 0; k < n; k++) {
    int camada = a[k] >> 8, dentro = janela[k] >> 5 & 1;
    unsigned cor = v->cores[a[k] & 255] & 0x7fff;
    if (camada == C_FIGURAS && (a[k] & 255) < 0xc0) camada = C_FIGURAS_SEM_SOMA; /* as quatro primeiras paletas nao entram na soma */
    if (quem) quem[k] = (uint8_t)camada;
    bool meia = v->meia;
    if (nas[v->apaga][dentro]) { cor = 0; if (v->apaga != 3) meia = false; }
    if (soma[dentro][camada]) {
      unsigned outra = fixa;
      if (v->soma_tela) { if (b[k] >> 8 == C_ATRAS) meia = false; else outra = v->cores[b[k] & 255] & 0x7fff; }
      if (v->tira) { cor = tira_cor(cor, outra); if (meia) cor = cor >> 1 & 0x3def; }
      else cor = meia ? media_cor(cor, outra) : junta_cor(cor, outra);
    }
    argb[k] = claro[0][cor & 31] | claro[1][cor >> 5 & 31] | claro[2][cor >> 10];
  }
}

void video_linha(const Video* v, int linha, uint32_t argb[TELA_L], uint8_t* quem) {
  static Faixa f[5];
  const int j[4] = { v->janela[0], v->janela[1], v->janela[2], v->janela[3] };
  uint8_t usa = v->tela | v->outra;
  if (v->apagado || !v->brilho) {
    for (int x = 0; x < TELA_L; x++) argb[x] = 0xff000000u;
    if (quem && v->apagado) memset(quem, C_ATRAS, TELA_L);
    if (v->apagado || !quem) return;
  }
  for (int i = 0; i < 3; i++) if (usa >> i & 1 && video_bits(v, i)) {
    if (v->modo == 7) video_giro(v, linha, 0, TELA_L, &f[i]); else video_fundo(v, i, linha, 0, TELA_L, v->fundo[i].h, v->fundo[i].v, NULL, NULL, &f[i]);
  }
  if (usa >> C_FIGURAS & 1) figuras(v, linha - 1, &f[C_FIGURAS]);
  video_mistura(v, f, 0, TELA_L, j, argb, quem);
}
