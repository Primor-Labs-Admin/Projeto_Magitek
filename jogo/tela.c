#include "tela.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "dados.h"
#include "filtro.h"
#include "nucleo.h"
#include "placa.h"
#include "png.h"
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "externo/stb_truetype.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

EMBUTE(fonte_cinzel, "fontes/Cinzel.ttf")
EMBUTE(fonte_media, "fontes/BarlowSemiCondensed-Medium.ttf")
EMBUTE(fonte_forte, "fontes/BarlowSemiCondensed-SemiBold.ttf")
EMBUTE(arte_cristal, "arte/cristal.png")
EMBUTE(arte_moldura, "arte/moldura.png")
EMBUTE(arte_emblema, "arte/emblema.png")
EMBUTE(arte_icones, "arte/icones.png")
EMBUTE(arte_pecas, "arte/pecas.png")
EMBUTE(arte_fundo, "arte/fundo.png")
EMBUTE(arte_texto, "arte/latao-texto.png")
EMBUTE(arte_loja, "arte/latao-loja.png")
EMBUTE(arte_comando, "arte/latao-comando.png")
EMBUTE(arte_cartao, "arte/latao-cartao.png")
EMBUTE(arte_medidor, "arte/latao-medidor.png")
EMBUTE(arte_retratos, "arte/retratos.png")

#define PEQ_L 428 /* imagem pequena do mundo, para os desfoques; largura maxima (21:9) */
#define PEQ_A 180
#define ATLAS 2048 /* em 4K as letras de todos os tamanhos do menu nao cabiam em 1024, e eram refeitas a toda hora */

float tela_l = 1280;
static SDL_Renderer* R;
static float esc = 1;
static stbtt_fontinfo fonte[3];
static SDL_Texture *t_jogo, *t_mundo, *t_nitido, *t_leve, *t_forte, *t_pequena, *t_passo, *t_original, *t_atlas, *t_retrato[19], *t_vinheta, *t_arena, *t_arena_nitida, *t_fino, *t_linhas, *t_grade;
static SDL_Texture* destino; /* onde a cena esta sendo desenhada; NULL = na tela */
static int peq_l = 320;
static bool na_placa; /* ha placa de video para reduzir e borrar */
static bool sombras;  /* e tambem para as cores e os contornos: placa.c */
static SDL_Texture *t_tinta[2], *cena[2]; /* cena[0], o mundo, e cena[1], a arena, com as cores escolhidas */

/* o jogo deixa uma borda preta de 8 pixels em volta, feita para sobrar fora das TVs de tubo: a imagem comeca depois dela */
#define BORDA 8
#define VIS_L (TELA_L - 2 * BORDA)
#define VIS_A (TELA_A - 2 * BORDA)

/* arena da batalha com a paisagem continuada dos lados e embaixo */
#define COMP_A (ARENA_A + CHAO_A)
static uint32_t composta[COMP_L * COMP_A];

typedef struct { uint32_t chave; short x, y, l, a, dx, dy; float avanco; } Letra;
#define N_LETRAS 4096
static Letra letras[N_LETRAS];
static int at_x, at_y, at_linha;

static void arte_inicia(void);
static void arte_escala(void);

static SDL_Texture* textura(int l, int a, int acesso, bool suave) {
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, suave ? "1" : "0");
  SDL_Texture* t = SDL_CreateTexture(R, SDL_PIXELFORMAT_ARGB8888, acesso, l, a);
  if (t) SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
  return t;
}

static void atlas_limpa(void) {
  uint32_t* zero = calloc(ATLAS * ATLAS, 4);
  if (zero) SDL_UpdateTexture(t_atlas, NULL, zero, ATLAS * 4);
  free(zero);
  memset(letras, 0, sizeof letras);
  at_x = at_y = at_linha = 0;
}

/* ---- arte do menu ---- */

/* cortes de arte/moldura.png, feitos por tools/prepara_arte.py */
enum { AM_CANTO = 278, AM_TIRA = 4, AM_CENTRO = 448, AM_TOPO = 398, AM_MEIO = 95, AM_PE = 392,
       AM_L = 2 * (AM_CANTO + AM_TIRA) + AM_CENTRO, AM_A = AM_TOPO + AM_MEIO + AM_PE + 2 * AM_TIRA };
/* da beira da figura ate a chapa do canto: canos dos lados, coroa em cima, engrenagem embaixo */
#define AM_FORA_X 10
#define AM_FORA_Y 105
#define AM_FORA_PE 65
#define AM_ESCALA 0.5f   /* unidades da tela por pixel da figura */
#define CRISTAL_ALTO 300.0f

#define ICONE_LADO 34.0f
#define N_ICONES 6

typedef struct { uint32_t* px; int l, a; SDL_Texture* t; } Figura;
static Figura f_cristal, f_moldura, f_emblema, f_icones;
static SDL_Texture* t_brilho;

/* Molduras finas de arte/latao-*.png, cortadas por tools/prepara_arte.py. col e lin: canto, centro e canto, com tiras de
 * AM_TIRA entre eles; fora: da beira da figura ate a linha do vidro (esquerda e direita, em cima, embaixo). */
typedef struct { const uint8_t *d, *fim; short col[3], lin[3], fora[3]; Figura f; } Latao;
static Latao latoes[N_LATOES] = {
  { arte_texto, arte_texto_fim, { 165, 208, 165 }, { 163, 192, 163 }, { 38, 38, 38 }, { 0 } },
  { arte_loja, arte_loja_fim, { 115, 314, 115 }, { 179, 0, 138 }, { 22, 86, 42 }, { 0 } },
  { arte_comando, arte_comando_fim, { 58, 83, 58 }, { 58, 83, 58 }, { 18, 19, 19 }, { 0 } },
  { arte_cartao, arte_cartao_fim, { 59, 78, 59 }, { 59, 0, 59 }, { 20, 20, 19 }, { 0 } },
  { arte_medidor, arte_medidor_fim, { 106, 87, 106 }, { 84, 0, 0 }, { 79, 22, 22 }, { 0 } } };

/* as pecas soltas aparecem em varios tamanhos: cada um e reduzido uma vez, do original */
#define N_TAMANHOS 8
static Figura f_pecas, f_fundo;
static struct { int lado; SDL_Texture* t; } peca_t[N_TAMANHOS];

/* rostos pintados: folha de 5 x 4; quem ainda nao tem pintura usa o retrato da ROM */
#define ROSTO_COLUNAS 5
#define ROSTO_LINHAS 4
static Figura f_retratos;
static struct { int n, l, a; unsigned uso; SDL_Texture* t; } rosto_t[24];
static unsigned rosto_uso;

static void le_figura(Figura* f, const uint8_t* d, const uint8_t* fim) { f->px = png_le(d, (size_t)(fim - d), &f->l, &f->a); }

static void figura_inteira(Figura* f) {
  if (f->px && (f->t = textura(f->l, f->a, SDL_TEXTUREACCESS_STATIC, true))) SDL_UpdateTexture(f->t, NULL, f->px, f->l * 4);
  free(f->px);
  f->px = NULL;
}

/* Recorte de uma figura que aparece bem menor que o original: reduzido aqui pela media da area, para nao serrilhar. */
static SDL_Texture* reduzida(const Figura* f, SDL_Rect o, int l, int a) {
  if (a > o.h || l > o.w) { l = o.w; a = o.h; }
  uint32_t* p = malloc((size_t)l * (size_t)a * 4);
  float* soma = malloc((size_t)l * 4 * sizeof *soma); /* azul, verde, vermelho e opacidade de cada ponto da linha que se forma */
  if (!p || !soma) { free(p); free(soma); return NULL; }
  /* roda no meio da luta, quando um rosto aparece: cada ponto do original e lido uma ou duas vezes e somado onde cai */
  float passo = (float)o.h / a, passo_x = (float)o.w / l;
  for (int y = 0; y < a; y++) {
    float y0 = y * passo, y1 = SDL_min(y0 + passo, o.h);
    memset(soma, 0, (size_t)l * 4 * sizeof *soma);
    for (int j = (int)y0; j < o.h && j < y1; j++) {
      const uint32_t* q = f->px + (o.y + j) * f->l + o.x;
      float wy = SDL_min(y1, j + 1) - SDL_max(y0, j);
      for (int x = 0; x < l; x++) {
        float x0 = x * passo_x, x1 = SDL_min(x0 + passo_x, o.w), *c = soma + 4 * x;
        for (int i = (int)x0; i < o.w && i < x1; i++) {
          uint32_t v = q[i];
          float wa = wy * (SDL_min(x1, i + 1) - SDL_max(x0, i)) * (v >> 24);
          c[0] += wa * (v & 255); c[1] += wa * (v >> 8 & 255); c[2] += wa * (v >> 16 & 255); c[3] += wa;
        }
      }
    }
    for (int x = 0; x < l; x++) {
      const float *c = soma + 4 * x, area = (y1 - y0) * (SDL_min(x * passo_x + passo_x, o.w) - x * passo_x);
      uint32_t v = SDL_min(255u, (uint32_t)(c[3] / area + 0.5f)) << 24;
      if (c[3] > 0) for (int k = 0; k < 3; k++) v |= SDL_min(255u, (uint32_t)(c[k] / c[3] + 0.5f)) << (8 * k);
      p[y * l + x] = v;
    }
  }
  free(soma);
  SDL_Texture* t = textura(l, a, SDL_TEXTUREACCESS_STATIC, true);
  if (t) SDL_UpdateTexture(t, NULL, p, l * 4);
  free(p);
  return t;
}

static void figura_reduz(Figura* f, int l, int a) {
  if (f->t) SDL_DestroyTexture(f->t);
  f->t = f->px ? reduzida(f, (SDL_Rect){ 0, 0, f->l, f->a }, l, a) : NULL;
}

static void arte_escala(void) {
  int a = (int)roundf(CRISTAL_ALTO * esc), i = (int)roundf(ICONE_LADO * esc);
  if (f_cristal.px) figura_reduz(&f_cristal, f_cristal.l * a / f_cristal.a, a);
  figura_reduz(&f_icones, i * N_ICONES, i);
  for (int k = 0; k < N_TAMANHOS; k++) { if (peca_t[k].t) SDL_DestroyTexture(peca_t[k].t); peca_t[k].t = NULL; peca_t[k].lado = 0; }
  for (size_t k = 0; k < SDL_arraysize(rosto_t); k++) { if (rosto_t[k].t) SDL_DestroyTexture(rosto_t[k].t); rosto_t[k].t = NULL; }
}

static void arte_inicia(void) {
  le_figura(&f_moldura, arte_moldura, arte_moldura_fim);
  if (f_moldura.l == AM_L && f_moldura.a == AM_A) figura_inteira(&f_moldura);
  le_figura(&f_emblema, arte_emblema, arte_emblema_fim);
  figura_inteira(&f_emblema);
  le_figura(&f_cristal, arte_cristal, arte_cristal_fim);
  le_figura(&f_icones, arte_icones, arte_icones_fim);
  le_figura(&f_pecas, arte_pecas, arte_pecas_fim);
  le_figura(&f_retratos, arte_retratos, arte_retratos_fim);
  le_figura(&f_fundo, arte_fundo, arte_fundo_fim);
  if (f_fundo.px && (f_fundo.t = textura(f_fundo.l, f_fundo.a, SDL_TEXTUREACCESS_STATIC, true))) SDL_UpdateTexture(f_fundo.t, NULL, f_fundo.px, f_fundo.l * 4);
  for (int k = 0; k < N_LATOES; k++) {
    Latao* m = &latoes[k];
    le_figura(&m->f, m->d, m->fim);
    int l = m->col[0] + m->col[1] + m->col[2] + 2 * AM_TIRA, a = m->lin[0] + m->lin[1] + m->lin[2] + (!!m->lin[1] + !!m->lin[2]) * AM_TIRA;
    if (m->f.l == l && m->f.a == a) figura_inteira(&m->f);
  }
  if ((t_brilho = textura(64, 64, SDL_TEXTUREACCESS_STATIC, true))) {
    uint32_t v[64 * 64];
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
      float dx = (x - 31.5f) / 31.5f, dy = (y - 31.5f) / 31.5f, d = 1 - sqrtf(dx * dx + dy * dy);
      v[y * 64 + x] = (uint32_t)(d > 0 ? 255 * d * d : 0) << 24 | 0xffffff;
    }
    SDL_UpdateTexture(t_brilho, NULL, v, 64 * 4);
    SDL_SetTextureBlendMode(t_brilho, SDL_BLENDMODE_ADD);
  }
  arte_escala();
}

/* Quem desenha. No Linux, sem driver de video, o proprio OpenGL desenha no processador e o SDL nao percebe. */
const char* tela_placa(bool* de_verdade) {
  static char s[160];
  SDL_RendererInfo i;
  if (SDL_GetRendererInfo(R, &i)) { *de_verdade = false; return "?"; }
  const char* nome = placa_nome(R);
  *de_verdade = !(i.flags & SDL_RENDERER_SOFTWARE) && !(nome && (strstr(nome, "llvmpipe") || strstr(nome, "softpipe") || strstr(nome, "Software")));
  SDL_snprintf(s, sizeof s, "%s%s%s%s", nome ? nome : "", nome ? ", " : "", i.name, i.flags & SDL_RENDERER_PRESENTVSYNC ? ", no passo da tela" : "");
  return s;
}

bool tela_na_placa(void) { return na_placa; }

bool tela_inicia(SDL_Renderer* r, bool sempre_na_placa) {
  R = r;
  SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
  const uint8_t* f[3] = { fonte_cinzel, fonte_media, fonte_forte };
  for (int i = 0; i < 3; i++) if (!stbtt_InitFont(&fonte[i], f[i], stbtt_GetFontOffsetForIndex(f[i], 0))) return false;
  t_jogo = textura(TELA_L, TELA_A, SDL_TEXTUREACCESS_STREAMING, false);
  t_mundo = textura(LARGO_L, TELA_A, SDL_TEXTUREACCESS_STREAMING, false);
  t_nitido = textura(LARGO_L * 4, VIS_A * 4, SDL_TEXTUREACCESS_TARGET, true);
  SDL_RendererInfo i;
  bool de_verdade;
  tela_placa(&de_verdade); /* um OpenGL que desenha no processador e mais lento que as contas daqui */
  na_placa = (de_verdade || sempre_na_placa) && !SDL_GetRendererInfo(R, &i) && !(i.flags & SDL_RENDERER_SOFTWARE) && i.flags & SDL_RENDERER_TARGETTEXTURE;
  if (na_placa) {
    t_pequena = textura(PEQ_L, PEQ_A, SDL_TEXTUREACCESS_TARGET, true);
    t_passo = textura(PEQ_L, PEQ_A, SDL_TEXTUREACCESS_TARGET, true);
    na_placa = t_pequena && t_passo;
    t_tinta[0] = textura(LARGO_L, TELA_A, SDL_TEXTUREACCESS_TARGET, false);
    t_tinta[1] = textura(COMP_L, COMP_A, SDL_TEXTUREACCESS_TARGET, false);
    sombras = na_placa && t_tinta[0] && t_tinta[1] && placa_inicia(R);
  }
  t_leve = textura(PEQ_L, PEQ_A, na_placa ? SDL_TEXTUREACCESS_TARGET : SDL_TEXTUREACCESS_STREAMING, true);
  t_forte = textura(PEQ_L, PEQ_A, na_placa ? SDL_TEXTUREACCESS_TARGET : SDL_TEXTUREACCESS_STREAMING, true);
  t_original = textura(TELA_L * 2, TELA_A * 2, SDL_TEXTUREACCESS_STREAMING, true);
  t_atlas = textura(ATLAS, ATLAS, SDL_TEXTUREACCESS_STATIC, true);
  t_vinheta = textura(64, 64, SDL_TEXTUREACCESS_STATIC, true);
  t_arena = textura(COMP_L, COMP_A, SDL_TEXTUREACCESS_STREAMING, false);
  t_arena_nitida = textura(COMP_L * 4, COMP_A * 4, SDL_TEXTUREACCESS_TARGET, true);
  if (!t_arena || !t_arena_nitida) return false;
  cena[0] = t_mundo; cena[1] = t_arena;
  if (!t_jogo || !t_mundo || !t_nitido || !t_leve || !t_forte || !t_original || !t_atlas || !t_vinheta) return false;
  uint32_t v[64 * 64];
  for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
    float a = (x - 31.5f) / 31.5f, b = (y - 31.5f) / 31.5f, d = (a * a + b * b - 0.45f) * 0.62f;
    v[y * 64 + x] = (uint32_t)(255 * (d < 0 ? 0 : d > 0.75f ? 0.75f : d)) << 24 | 0x05060f;
  }
  SDL_UpdateTexture(t_vinheta, NULL, v, 64 * 4);
  atlas_limpa();
  arte_inicia();
  return true;
}

void tela_comeca(void) {
  int l, a;
  SDL_GetRendererOutputSize(R, &l, &a);
  float e = (float)a / 720;
  if (e < 0.25f) e = 0.25f;
  if (l / e < 960) e = l / 960.0f; /* janela mais estreita que 4:3: sobra faixa embaixo */
  if (fabsf(e - esc) > 0.0001f) { esc = e; atlas_limpa(); arte_escala(); }
  tela_l = l / e;
  peq_l = (int)(tela_l / 4);
  if (peq_l > PEQ_L) peq_l = PEQ_L;
  SDL_SetRenderDrawColor(R, 0, 0, 0, 255);
  SDL_RenderClear(R);
}

Cor alfa(Cor c, float a) { return (c & 0xffffff) | (uint32_t)((c >> 24) * (a < 0 ? 0 : a > 1 ? 1 : a)) << 24; }

static SDL_FRect ret(float x, float y, float l, float a) {
  /* bordas em pixels inteiros: linhas finas ficam finas */
  float x0 = roundf(x * esc), y0 = roundf(y * esc), x1 = roundf((x + l) * esc), y1 = roundf((y + a) * esc);
  return (SDL_FRect){ x0, y0, x1 - x0 < 1 ? 1 : x1 - x0, y1 - y0 < 1 ? 1 : y1 - y0 };
}

void caixa(float x, float y, float l, float a, Cor c) {
  if (l <= 0 || a <= 0) return;
  SDL_FRect f = ret(x, y, l, a);
  SDL_SetRenderDrawColor(R, c >> 16 & 255, c >> 8 & 255, c & 255, c >> 24);
  SDL_RenderFillRectF(R, &f);
}

void degrade(float x, float y, float l, float a, Cor de, Cor ate, bool horizontal) {
  SDL_FRect f = ret(x, y, l, a);
  SDL_Color c0 = { de >> 16 & 255, de >> 8 & 255, de & 255, de >> 24 }, c1 = { ate >> 16 & 255, ate >> 8 & 255, ate & 255, ate >> 24 };
  SDL_Vertex v[4] = {
    { { f.x, f.y }, c0, { 0, 0 } }, { { f.x + f.w, f.y }, horizontal ? c1 : c0, { 0, 0 } },
    { { f.x + f.w, f.y + f.h }, c1, { 0, 0 } }, { { f.x, f.y + f.h }, horizontal ? c0 : c1, { 0, 0 } } };
  static const int ordem[6] = { 0, 1, 2, 0, 2, 3 };
  SDL_RenderGeometry(R, NULL, v, 4, ordem, 6);
}

static const Letra* letra_de(int f, int corpo, int cp) {
  uint32_t chave = (uint32_t)cp | (uint32_t)corpo << 16 | (uint32_t)(f + 1) << 28;
  uint32_t h = chave * 2654435761u >> 20;
  while (letras[h].chave && letras[h].chave != chave) h = (h + 1) & (N_LETRAS - 1);
  Letra* g = &letras[h];
  if (g->chave) return g;
  float s = stbtt_ScaleForPixelHeight(&fonte[f], (float)corpo);
  int l = 0, a = 0, dx = 0, dy = 0, av, lsb;
  uint8_t* m = stbtt_GetCodepointBitmap(&fonte[f], s, s, cp, &l, &a, &dx, &dy);
  stbtt_GetCodepointHMetrics(&fonte[f], cp, &av, &lsb);
  if (at_x + l + 1 > ATLAS) { at_x = 0; at_y += at_linha + 1; at_linha = 0; }
  if (at_y + a > ATLAS) { stbtt_FreeBitmap(m, NULL); atlas_limpa(); return letra_de(f, corpo, cp); }
  *g = (Letra){ chave, (short)at_x, (short)at_y, (short)l, (short)a, (short)dx, (short)dy, av * s };
  if (m && l && a) {
    uint32_t* p = malloc((size_t)(l * a) * 4);
    if (p) {
      for (int i = 0; i < l * a; i++) p[i] = (uint32_t)m[i] << 24 | 0xffffff;
      SDL_Rect q = { at_x, at_y, l, a };
      SDL_UpdateTexture(t_atlas, &q, p, l * 4);
      free(p);
    }
    at_x += l + 1;
    if (a > at_linha) at_linha = a;
  }
  stbtt_FreeBitmap(m, NULL);
  return g;
}

static int proximo(const char** s) {
  const uint8_t* p = (const uint8_t*)*s;
  int c = *p++;
  if (c >= 0xe0 && p[0] && p[1]) { c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63); p += 2; }
  else if (c >= 0xc0 && p[0]) { c = (c & 31) << 6 | (p[0] & 63); p++; }
  *s = (const char*)p;
  return c;
}

float texto_largura(int f, float corpo, const char* s) {
  int c = (int)roundf(corpo * esc);
  float l = 0;
  while (*s) l += letra_de(f, c, proximo(&s))->avanco;
  return l / esc;
}

float escreve(int f, float corpo, float x, float y, int alinha, Cor cor, const char* s) {
  float larg = texto_largura(f, corpo, s);
  if (alinha == CENTRO) x -= larg / 2;
  if (alinha == DIREITA) x -= larg;
  int c = (int)roundf(corpo * esc), sobe, desce, entre;
  stbtt_GetFontVMetrics(&fonte[f], &sobe, &desce, &entre);
  float base = roundf(y * esc + sobe * stbtt_ScaleForPixelHeight(&fonte[f], (float)c));
  float px = x * esc;
  for (int passo = 0; passo < 2; passo++) { /* sombra e depois a letra */
    const char* t = s;
    float qx = px + (passo ? 0 : esc), qy = base + (passo ? 0 : esc);
    if (passo) SDL_SetTextureColorMod(t_atlas, cor >> 16 & 255, cor >> 8 & 255, cor & 255);
    else SDL_SetTextureColorMod(t_atlas, 4, 5, 18);
    SDL_SetTextureAlphaMod(t_atlas, (uint8_t)(passo ? cor >> 24 : (cor >> 24) * 3 / 5));
    while (*t) {
      const Letra* g = letra_de(f, c, proximo(&t));
      if (g->l) {
        SDL_Rect o = { g->x, g->y, g->l, g->a };
        SDL_FRect d = { roundf(qx) + g->dx, roundf(qy) + g->dy, g->l, g->a };
        SDL_RenderCopyF(R, t_atlas, &o, &d);
      }
      qx += g->avanco;
    }
  }
  return larg;
}

void escreve_quebrado(int f, float corpo, float x, float y, float larg, Cor c, const char* s) {
  char linha[200] = "", palavra[80];
  size_t n = 0;
  while (*s) {
    size_t k = 0;
    while (*s == ' ') s++;
    while (*s && *s != ' ' && k < 79) palavra[k++] = *s++;
    palavra[k] = 0;
    if (!k) break;
    char tenta[300];
    SDL_snprintf(tenta, sizeof tenta, "%s%s%s", linha, n ? " " : "", palavra);
    if (n && texto_largura(f, corpo, tenta) > larg) {
      escreve(f, corpo, x, y, ESQUERDA, c, linha);
      y += corpo * 1.15f;
      SDL_strlcpy(linha, palavra, sizeof linha);
    } else SDL_strlcpy(linha, tenta, sizeof linha);
    n = strlen(linha);
  }
  if (n) escreve(f, corpo, x, y, ESQUERDA, c, linha);
}

void barra(float x, float y, float l, float a, float parte, Cor c) {
  parte = parte < 0 ? 0 : parte > 1 ? 1 : parte;
  caixa(x, y, l, a, alfa(0xff05060fu, (c >> 24) / 255.0f * 0.65f));
  caixa(x, y, l * parte, a, c);
}

/* tira de triangulos entre dois raios, com borda suave */
static void arco(float cx, float cy, float raio, float grosso, float a0, float a1, Cor c) {
  int n = (int)(fabsf(a1 - a0) * 8) + 2;
  if (n > 60) n = 60;
  SDL_Vertex v[61 * 4];
  int idx[60 * 18], k = 0;
  SDL_Color cheia = { c >> 16 & 255, c >> 8 & 255, c & 255, c >> 24 }, nada = cheia;
  nada.a = 0;
  float r[4] = { raio * esc - grosso * esc / 2 - 0.6f, raio * esc - grosso * esc / 2 + 0.6f, raio * esc + grosso * esc / 2 - 0.6f, raio * esc + grosso * esc / 2 + 0.6f };
  if (r[0] < 0) r[0] = r[1] = 0;
  for (int i = 0; i <= n; i++) {
    float t = a0 + (a1 - a0) * i / n;
    for (int j = 0; j < 4; j++)
      v[i * 4 + j] = (SDL_Vertex){ { cx * esc + cosf(t) * r[j], cy * esc + sinf(t) * r[j] }, (j == 0 && r[0] > 0) || j == 3 ? nada : cheia, { 0, 0 } };
    if (i < n) for (int j = 0; j < 3; j++) {
      int p = i * 4 + j;
      int q[6] = { p, p + 1, p + 5, p, p + 5, p + 4 };
      memcpy(idx + k, q, sizeof q); k += 6;
    }
  }
  SDL_RenderGeometry(R, NULL, v, (n + 1) * 4, idx, k);
}

void anel(float cx, float cy, float raio, float parte, Cor c) {
  const float volta = 6.2831853f;
  arco(cx, cy, raio, 2.6f, 0, volta, alfa(0xff05060fu, (c >> 24) / 255.0f * 0.6f));
  if (parte > 0) arco(cx, cy, raio, 2.6f, -volta / 4, -volta / 4 + volta * (parte > 1 ? 1 : parte), c);
}

static void traco(float x0, float y0, float x1, float y1, float grosso, Cor c) {
  float dx = x1 - x0, dy = y1 - y0, d = sqrtf(dx * dx + dy * dy);
  if (d < 0.001f) return;
  float nx = -dy / d, ny = dx / d, w[4] = { -grosso * esc / 2 - 0.5f, -grosso * esc / 2 + 0.5f, grosso * esc / 2 - 0.5f, grosso * esc / 2 + 0.5f };
  SDL_Color cheia = { c >> 16 & 255, c >> 8 & 255, c & 255, c >> 24 }, nada = cheia;
  nada.a = 0;
  SDL_Vertex v[8];
  for (int j = 0; j < 4; j++) {
    SDL_Color q = j == 0 || j == 3 ? nada : cheia;
    v[j] = (SDL_Vertex){ { x0 * esc + nx * w[j], y0 * esc + ny * w[j] }, q, { 0, 0 } };
    v[j + 4] = (SDL_Vertex){ { x1 * esc + nx * w[j], y1 * esc + ny * w[j] }, q, { 0, 0 } };
  }
  static const int idx[18] = { 0, 1, 5, 0, 5, 4, 1, 2, 6, 1, 6, 5, 2, 3, 7, 2, 7, 6 };
  SDL_RenderGeometry(R, NULL, v, 8, idx, 18);
}

/* Icone em tracos, numa grade de 24x24. "M x y" comeca, "L x y" liga, "C x y r" faz um circulo. */
void icone(const char* d, float x, float y, float lado, Cor c) {
  float e = lado / 24, px = 0, py = 0;
  while (*d) {
    char op = *d++;
    if (op == ' ') continue;
    char* fim;
    float a = strtof(d, &fim); d = fim;
    float b = strtof(d, &fim); d = fim;
    if (op == 'C') { float r = strtof(d, &fim); d = fim; arco(x + a * e, y + b * e, r * e, 1.7f, 0, 6.2831853f, c); }
    if (op == 'L') traco(x + px * e, y + py * e, x + a * e, y + b * e, 1.7f, c);
    px = a; py = b;
  }
}

void moldura(float x, float y, float l, float a, float op) {
  float f = 1.4f;
  Cor b = alfa(LATAO, 0.85f * op), k = alfa(COBRE, 0.55f * op);
  caixa(x, y, l, f, b); caixa(x, y + a - f, l, f, b); caixa(x, y + f, f, a - 2 * f, b); caixa(x + l - f, y + f, f, a - 2 * f, b);
  /* fio interno de cobre, interrompido nos cantos por um pequeno losango */
  float d = 5, c = 15;
  if (l < 60 || a < 60) return;
  caixa(x + c, y + d, l - 2 * c, 1, k); caixa(x + c, y + a - d - 1, l - 2 * c, 1, k);
  caixa(x + d, y + c, 1, a - 2 * c, k); caixa(x + l - d - 1, y + c, 1, a - 2 * c, k);
  for (int i = 0; i < 4; i++) {
    float cx = i & 1 ? x + l - 10 : x + 10, cy = i & 2 ? y + a - 10 : y + 10, s = i & 1 ? -1 : 1, t = i & 2 ? -1 : 1;
    traco(cx - 4 * s, cy + 5 * t, cx - 4 * s, cy - 4 * t, 1.1f, b); traco(cx - 4 * s, cy - 4 * t, cx + 5 * s, cy - 4 * t, 1.1f, b);
    traco(cx - 4 * s, cy + 5 * t, cx + 5 * s, cy - 4 * t, 1.1f, b);
  }
}

/* ---- a imagem pequena por tras dos vidros ----
 * Uma copia da cena com 180 de altura, em dois desfoques. So e feita quando alguem a usa no quadro: no campo, sem menu
 * aberto, ninguem usa. Com placa de video, quem reduz e borra e ela; o processador so faz isso sem placa. */
enum { DE_MUNDO, DE_ARENA, DE_PINTURA };
static uint32_t cor_mundo[LARGO_L * TELA_A], pequena[PEQ_L * PEQ_A];
static bool tem_pequena, tem_leve, tem_forte;
static int pequena_de;
static float desloca, pequena_desloca;
static float mundo_vis = VIS_L;             /* colunas do jogo a mostrar */
static SDL_FRect pintura_onde;              /* a pintura do menu inicial, em unidades da tela */

static void cena_nova(int de) { pequena_de = de; pequena_desloca = desloca; tem_pequena = tem_leve = tem_forte = false; }

static void desfoca(uint32_t* p, int l, int a, int raio) {
  static uint32_t tmp[PEQ_L * PEQ_A];
  for (int passe = 0; passe < 2; passe++) for (int eixo = 0; eixo < 2; eixo++) {
    int n = eixo ? a : l, m = eixo ? l : a, passo = eixo ? l : 1, salto = eixo ? 1 : l, d = 2 * raio + 1;
    for (int j = 0; j < m; j++) {
      const uint32_t* o = p + j * salto;
      uint32_t* s = tmp + j * salto;
      int r = 0, g = 0, b = 0;
      for (int i = -raio; i <= raio; i++) {
        uint32_t c = o[(i < 0 ? 0 : i >= n ? n - 1 : i) * passo];
        r += c >> 16 & 255; g += c >> 8 & 255; b += c & 255;
      }
      for (int i = 0; i < n; i++) {
        s[i * passo] = 0xff000000u | (uint32_t)(r / d) << 16 | (uint32_t)(g / d) << 8 | (uint32_t)(b / d);
        uint32_t e = o[(i + raio + 1 >= n ? n - 1 : i + raio + 1) * passo], f = o[(i - raio < 0 ? 0 : i - raio) * passo];
        r += (int)(e >> 16 & 255) - (int)(f >> 16 & 255); g += (int)(e >> 8 & 255) - (int)(f >> 8 & 255); b += (int)(e & 255) - (int)(f & 255);
      }
    }
    memcpy(p, tmp, (size_t)(l * a) * 4);
  }
}

/* Media de 2 * raio + 1 pontos vizinhos, duas vezes em cada eixo, como desfoca(): copias deslocadas, cada uma com o peso
 * que deixa todas iguais no fim. Meio ponto de desvio faz a placa misturar dois vizinhos numa copia so. */
static void borra_na_placa(SDL_Texture* de, SDL_Texture* para, int raio) {
  const SDL_Rect o = { 0, 0, peq_l, PEQ_A };
  for (int passe = 0; passe < 4; passe++) {
    SDL_Texture* alvo = passe & 1 ? para : t_passo;
    float soma = 0;
    SDL_SetRenderTarget(R, alvo);
    SDL_SetTextureAlphaMod(de, 255);
    SDL_RenderCopy(R, de, &o, &o); /* na beira, onde as deslocadas nao chegam */
    for (int k = -raio; k <= raio; k += 2) {
      float peso = k < raio ? 2 : 1, d = k < raio ? k + 0.5f : k;
      soma += peso;
      SDL_FRect f = { passe < 2 ? d : 0, passe < 2 ? 0 : d, peq_l, PEQ_A };
      SDL_SetTextureAlphaMod(de, (uint8_t)(255 * peso / soma + 0.5f));
      SDL_RenderCopyF(R, de, &o, &f);
    }
    SDL_SetTextureAlphaMod(de, 255);
    de = alvo;
  }
  SDL_SetRenderTarget(R, destino);
}

static void reduz_na_placa(void) {
  SDL_Texture* t = pequena_de == DE_PINTURA ? f_fundo.t : cena[pequena_de == DE_ARENA];
  float q = peq_l / tela_l;
  SDL_SetRenderTarget(R, t_pequena);
  SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear);
  SDL_SetTextureAlphaMod(t, 255);
  if (pequena_de == DE_MUNDO) {
    int e = (int)floorf(LARGO_L / 2 - mundo_vis / 2), l = LARGO_L - 2 * e; /* uma coluna do jogo por ponto */
    SDL_Rect o = { e, BORDA, l, VIS_A };
    SDL_FRect d = { peq_l / 2.0f + pequena_desloca / 4 - l / 2.0f, 0, l, PEQ_A };
    SDL_RenderCopy(R, t, &o, NULL);
    for (int k = -1; k <= 1; k++) { /* alem do que ha, espelha o cenario */
      SDL_FRect f = { d.x + k * l, 0, l, PEQ_A };
      SDL_RenderCopyExF(R, t, &o, &f, 0, NULL, k ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    }
  } else if (pequena_de == DE_ARENA) {
    float e = arena_escala() * q;
    SDL_FRect d = { peq_l / 2.0f - COMP_L * e / 2, 0, COMP_L * e, COMP_A * e };
    SDL_RenderCopy(R, t, &(SDL_Rect){ 0, COMP_A - 1, COMP_L, 1 }, NULL);
    SDL_RenderCopyF(R, t, NULL, &d);
  } else SDL_RenderCopyF(R, t, NULL, &(SDL_FRect){ pintura_onde.x * q, pintura_onde.y * q, pintura_onde.w * q, pintura_onde.h * q });
  SDL_SetTextureScaleMode(t, pequena_de == DE_PINTURA ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
  SDL_SetRenderTarget(R, destino);
}

static void reduz_no_processador(void) {
  uint32_t* p = pequena;
  if (pequena_de == DE_MUNDO) {
    float meio = peq_l / 2.0f + pequena_desloca / 4; /* o jogo de 4:3 ocupa 960 de largura, 240 na imagem pequena */
    int e = (int)floorf(LARGO_L / 2 - mundo_vis / 2), d = LARGO_L - e;
    for (int x = 0; x < peq_l; x++) {
      int gx = (int)floorf(LARGO_L / 2 + (x + 0.5f - meio) * VIS_L / 240);
      if (gx < e) gx = 2 * e - 1 - gx; /* alem do que ha, espelha o cenario */
      if (gx >= d) gx = 2 * d - 1 - gx;
      gx = gx < e ? e : gx >= d ? d - 1 : gx;
      for (int y = 0; y < PEQ_A; y++) p[y * peq_l + x] = cor_mundo[(BORDA + (y * 2 + 1) * VIS_A / (2 * PEQ_A)) * LARGO_L + gx];
    }
  } else if (pequena_de == DE_ARENA) {
    float e = arena_escala();
    for (int j = 0; j < PEQ_A; j++) for (int i = 0; i < peq_l; i++) {
      int x = (int)((i + 0.5f) * 4 / e + (COMP_L - tela_l / e) / 2), y = (int)((j + 0.5f) * 4 / e);
      p[j * peq_l + i] = composta[(y >= COMP_A ? COMP_A - 1 : y) * COMP_L + (x < 0 ? 0 : x >= COMP_L ? COMP_L - 1 : x)];
    }
  } else {
    float k = pintura_onde.w / f_fundo.l;
    for (int j = 0; j < PEQ_A; j++) for (int i = 0; i < peq_l; i++) {
      int u = (int)((i * tela_l / peq_l - pintura_onde.x) / k), v = (int)((j * 4 + 2 - pintura_onde.y) / k);
      p[j * peq_l + i] = f_fundo.px[(v < 0 ? 0 : v >= f_fundo.a ? f_fundo.a - 1 : v) * f_fundo.l + (u < 0 ? 0 : u >= f_fundo.l ? f_fundo.l - 1 : u)];
    }
  }
}

static void borra(SDL_Texture* para, int raio) {
  if (!tem_pequena) { if (na_placa) reduz_na_placa(); else reduz_no_processador(); tem_pequena = true; }
  if (na_placa) { borra_na_placa(tem_leve ? t_leve : t_pequena, para, raio); return; }
  SDL_Rect q = { 0, 0, peq_l, PEQ_A };
  desfoca(pequena, peq_l, PEQ_A, raio);
  SDL_UpdateTexture(para, &q, pequena, peq_l * 4);
}
/* chamar antes de usar t_leve e t_forte */
static void pede_leve(void) { if (!tem_leve) { borra(t_leve, 1); tem_leve = true; } }
static void pede_forte(void) {
  if (tem_forte) return;
  if (pequena_de != DE_ARENA) pede_leve();
  borra(t_forte, 4);
  tem_forte = true;
}

static Cor vidro_alto = 0xc6232a66u, vidro_baixo = 0xcc12152fu;
void tela_vidro(uint32_t c) {
  vidro_alto = c ? 0xc6000000u | (c & 0xffffff) : 0xc6232a66u;
  vidro_baixo = c ? 0xcc000000u | (c >> 1 & 0x7f7f7f) : 0xcc12152fu;
}

static void vidro(float x, float y, float l, float a, float op) {
  if (op <= 0) return;
  pede_forte();
  SDL_FRect d = ret(x, y, l, a);
  float q = peq_l / tela_l;
  SDL_Rect o = { (int)(x * q), (int)(y * q), (int)(l * q) + 1, (int)(a * q) + 1 };
  SDL_Rect lim = { 0, 0, peq_l, PEQ_A };
  /* parte fora da tela (gaveta entrando) nao tem mundo atras */
  if (SDL_IntersectRect(&o, &lim, &o)) {
    SDL_FRect p = { o.x / q * esc, o.y / q * esc, o.w / q * esc, o.h / q * esc };
    SDL_Rect corte = { (int)d.x, (int)d.y, (int)d.w, (int)d.h };
    SDL_RenderSetClipRect(R, &corte);
    SDL_SetTextureAlphaMod(t_forte, (uint8_t)(255 * op));
    SDL_RenderCopyF(R, t_forte, &o, &p);
    SDL_RenderSetClipRect(R, NULL);
  }
  degrade(x, y, l, a, alfa(vidro_alto, op), alfa(vidro_baixo, op), false);
}

void painel(float x, float y, float l, float a, float op) {
  vidro(x, y, l, a, op);
  if (op > 0) moldura(x, y, l, a, op);
}

static void figura(const Figura* f, const SDL_Rect* o, float x, float y, float l, float a, float op) {
  if (!f->t || op <= 0) return;
  SDL_FRect d = ret(x, y, l, a);
  int tl, ta;
  SDL_QueryTexture(f->t, NULL, NULL, &tl, &ta);
  if (ta == (int)roundf(a * esc)) { d.w = o ? o->w : tl; d.h = ta; } /* um pixel da figura por pixel da tela */
  SDL_SetTextureAlphaMod(f->t, (uint8_t)(255 * (op > 1 ? 1 : op)));
  SDL_RenderCopyF(R, f->t, o, &d);
}

void cristal(float cx, float y, float op) {
  if (!f_cristal.t || op <= 0) return;
  float l = CRISTAL_ALTO * f_cristal.l / f_cristal.a, pulso = 0.5f + 0.5f * sinf(SDL_GetTicks() / 1400.0f);
  if (t_brilho) {
    SDL_FRect b = ret(cx - l * 0.95f, y - 10, l * 1.9f, CRISTAL_ALTO + 20);
    SDL_SetTextureColorMod(t_brilho, 70, 96, 230);
    SDL_SetTextureAlphaMod(t_brilho, (uint8_t)(255 * op * (0.35f + 0.35f * pulso)));
    SDL_RenderCopyF(R, t_brilho, NULL, &b);
  }
  figura(&f_cristal, NULL, cx - l / 2, y, l, CRISTAL_ALTO, op);
}

float emblema(float cx, float y, float l, float op) {
  float a = f_emblema.l ? l * f_emblema.a / f_emblema.l : 0;
  figura(&f_emblema, NULL, cx - l / 2, y, l, a, op);
  return a;
}

void icone_menu(int n, float x, float y, float op) {
  int tl, ta;
  if (!f_icones.t) return;
  SDL_QueryTexture(f_icones.t, NULL, NULL, &tl, &ta);
  SDL_Rect o = { n * ta, 0, ta, ta };
  figura(&f_icones, &o, x, y, ICONE_LADO, ICONE_LADO, op);
}

/* Moldura de latao: cantos, coroa, pe e canos no tamanho certo; so os trechos retos entre eles esticam. */
void painel_nobre(float x, float y, float l, float a, float op) {
  const float e = AM_ESCALA;
  if (!f_moldura.t || l < (2 * (AM_CANTO - AM_FORA_X) + AM_CENTRO) * e || a < (AM_TOPO + AM_MEIO + AM_PE - AM_FORA_Y - AM_FORA_PE) * e) {
    painel(x, y, l, a, op);
    return;
  }
  if (op <= 0) return;
  vidro(x + 13, y + 9, l - 26, a - 18, op); /* a beira fica escondida atras do latao */
  float fx = x - AM_FORA_X * e, fy = y - AM_FORA_Y * e, fl = l + 2 * AM_FORA_X * e, fa = a + (AM_FORA_Y + AM_FORA_PE) * e;
  float vao_x = (fl - (2 * AM_CANTO + AM_CENTRO) * e) / 2, vao_y = (fa - (AM_TOPO + AM_MEIO + AM_PE) * e) / 2;
  const int cx[6] = { 0, AM_CANTO, AM_CANTO + AM_TIRA, AM_CANTO + AM_TIRA + AM_CENTRO, AM_L - AM_CANTO, AM_L };
  const int cy[6] = { 0, AM_TOPO, AM_TOPO + AM_TIRA, AM_TOPO + AM_TIRA + AM_MEIO, AM_A - AM_PE, AM_A };
  float px[6] = { fx, fx + AM_CANTO * e }, py[6] = { fy, fy + AM_TOPO * e };
  px[2] = px[1] + vao_x; px[3] = px[2] + AM_CENTRO * e; px[4] = px[3] + vao_x; px[5] = fx + fl;
  py[2] = py[1] + vao_y; py[3] = py[2] + AM_MEIO * e; py[4] = py[3] + vao_y; py[5] = fy + fa;
  SDL_SetTextureAlphaMod(f_moldura.t, (uint8_t)(255 * (op > 1 ? 1 : op)));
  for (int j = 0; j < 5; j++) for (int i = 0; i < 5; i++) {
    if (j > 0 && j < 4 && i > 0 && i < 4) continue; /* o vidro */
    SDL_Rect o = { cx[i], cy[j], cx[i + 1] - cx[i], cy[j + 1] - cy[j] };
    if (i & 1) { o.x += 1; o.w = 2; } /* longe das pecas vizinhas, que a suavizacao misturaria */
    if (j & 1) { o.y += 1; o.h = 2; }
    if (((i & 1) && px[i + 1] - px[i] < 0.01f) || ((j & 1) && py[j + 1] - py[j] < 0.01f)) continue;
    SDL_FRect d = ret(px[i], py[j], px[i + 1] - px[i], py[j + 1] - py[j]);
    SDL_RenderCopyF(R, f_moldura.t, &o, &d);
  }
}

/* Divide um lado da moldura em ate cinco trechos: canto, tira, centro, tira, canto. Sem espaco para o centro, a tira
 * cobre tudo. o: de onde sai na figura; d: onde fica na tela; devolve quantos. */
static int trechos_latao(const short* p, float de, float ate, float centro, int* o, int* ol, float* d) {
  const float e = AM_ESCALA;
  int n = 0, fim = p[0] + AM_TIRA + (p[1] ? p[1] + AM_TIRA : 0);
  d[0] = de; o[0] = 0; ol[0] = p[0]; d[++n] = de + p[0] * e;
  if (!p[2]) return n;
  float ultimo = ate - p[2] * e, c0 = (centro < 0 ? (de + ate) / 2 : centro) - p[1] * e / 2, c1 = c0 + p[1] * e;
  o[n] = p[0] + 1; ol[n] = 2;
  if (p[1] && c0 >= d[1] && c1 <= ultimo) {
    d[++n] = c0; o[n] = p[0] + AM_TIRA; ol[n] = p[1];
    d[++n] = c1; o[n] = p[0] + AM_TIRA + p[1] + 1; ol[n] = 2;
  }
  d[++n] = ultimo; o[n] = fim; ol[n] = p[2];
  d[++n] = ate;
  return n;
}

void latao(int qual, float x, float y, float l, float a, float centro, float op) {
  const Latao* m = &latoes[qual];
  const float e = AM_ESCALA;
  float x0 = x - m->fora[0] * e, x1 = x + l + m->fora[0] * e, y0 = y - m->fora[1] * e, y1 = y + a + m->fora[2] * e;
  if (!m->f.t || x1 - x0 < (m->col[0] + m->col[2]) * e || y1 - y0 < (m->lin[0] + m->lin[2]) * e - 0.5f) { painel(x, y, l, a, op); return; }
  if (op <= 0) return;
  int ox[5], ol[5], oy[5], oa[5];
  float dx[6], dy[6];
  int nx = trechos_latao(m->col, x0, x1, centro, ox, ol, dx), ny = trechos_latao(m->lin, y0, y1, -1, oy, oa, dy);
  vidro(x, y, l, a, op);
  SDL_SetTextureAlphaMod(m->f.t, (uint8_t)(255 * (op > 1 ? 1 : op)));
  for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) {
    if (dx[i + 1] - dx[i] < 0.01f || dy[j + 1] - dy[j] < 0.01f) continue;
    SDL_Rect o = { ox[i], oy[j], ol[i], oa[j] };
    SDL_FRect d = ret(dx[i], dy[j], dx[i + 1] - dx[i], dy[j + 1] - dy[j]);
    SDL_RenderCopyF(R, m->f.t, &o, &d);
  }
}

static void peca_virada(int n, float x, float y, float lado, float op, bool virada) {
  int px = (int)roundf(lado * esc), k = 0;
  if (px < 1 || op <= 0 || !f_pecas.px) return;
  while (k < N_TAMANHOS - 1 && peca_t[k].t && peca_t[k].lado != px) k++;
  if (peca_t[k].lado != px || !peca_t[k].t) {
    if (peca_t[k].t) SDL_DestroyTexture(peca_t[k].t);
    Figura f = { f_pecas.px, f_pecas.l, f_pecas.a, NULL };
    figura_reduz(&f, px * N_PECAS, px);
    peca_t[k].t = f.t; peca_t[k].lado = px;
    if (!f.t) return;
  }
  int ta;
  SDL_QueryTexture(peca_t[k].t, NULL, NULL, NULL, &ta);
  SDL_Rect o = { n * ta, 0, ta, ta };
  SDL_FRect d = { roundf(x * esc), roundf(y * esc), (float)px, (float)px };
  SDL_SetTextureAlphaMod(peca_t[k].t, (uint8_t)(255 * (op > 1 ? 1 : op)));
  SDL_RenderCopyExF(R, peca_t[k].t, &o, &d, 0, NULL, virada ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

void peca(int n, float x, float y, float lado, float op) { peca_virada(n, x, y, lado, op, false); }

void mao(float x, float y, float lado, float op) { /* x, y: ponta do dedo, que fica a 37% da altura da peca */
  peca(P_MAO, x - lado * 0.97f + 2 * sinf(SDL_GetTicks() / 170.0f), y - lado * 0.37f, lado, op);
}

void mao_esquerda(float x, float y, float lado, float op) {
  peca_virada(P_MAO, x - lado * 0.03f - 2 * sinf(SDL_GetTicks() / 170.0f), y - lado * 0.37f, lado, op, true);
}

/* ---- mundo ---- */

/* Contornos lisos: a imagem ja ampliada 4 vezes; a textura so existe depois do primeiro uso */
static void sobe_contorno(const uint32_t* p, int l, int a) {
  static uint32_t grande[LARGO_L * 4 * TELA_A * 4];
  if (!t_fino && !(t_fino = textura(LARGO_L * 4, TELA_A * 4, SDL_TEXTUREACCESS_STREAMING, true))) return;
  filtro_contorno(p, l, a, grande);
  SDL_UpdateTexture(t_fino, &(SDL_Rect){ 0, 0, l * 4, a * 4 }, grande, l * 16);
}

/* a imagem de agora vai para a placa; as cores, ela mesma muda, ou o processador antes */
static void sobe_cena(int qual, const uint32_t* px, int l, int a) {
  SDL_Texture* t = qual ? t_arena : t_mundo;
  if (filtro_atual == F_CONTORNO && !sombras) sobe_contorno(px, l, a);
  if (filtro_atual != F_CONTORNO || na_placa) SDL_UpdateTexture(t, NULL, px, l * 4);
  cena[qual] = t;
  if (sombras && filtro_muda_cores()) placa_passa(S_CORES, t, NULL, cena[qual] = t_tinta[qual], NULL);
}

/* amplia 4 vezes para a textura alvo: pixels nitidos, misturados com os vizinhos, ou com os contornos refeitos */
static void amplia(SDL_Texture* de, const SDL_Rect* o, SDL_Texture* alvo, const SDL_Rect* d) {
  if (filtro_atual == F_CONTORNO && sombras) { placa_passa(S_CONTORNO, de, o, alvo, d); return; }
  bool mistura = filtro_atual == F_SUAVE || filtro_atual == F_TUBO;
  SDL_SetTextureScaleMode(de, mistura ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
  SDL_SetRenderTarget(R, alvo);
  SDL_RenderCopy(R, de, o, d);
  SDL_SetRenderTarget(R, destino);
  SDL_SetTextureScaleMode(de, SDL_ScaleModeNearest);
}

/* Linhas de TV sobre a imagem: duas texturas de um pixel de espessura, esticadas, que escurecem o que esta embaixo.
 * d comeca no alto da tela; linha = altura de uma linha do jogo, em pixels da tela. */
static void linhas_de_tv(SDL_FRect d, float linha) {
  static int feita_l, feita_a, feito_filtro;
  static float feita_linha;
  if (filtro_atual != F_LINHAS && filtro_atual != F_TUBO) return;
  int l = (int)ceilf(d.w), a = (int)ceilf(d.h);
  if (l < 1 || a < 1) return;
  if (filtro_atual == F_TUBO) pede_forte();
  if (!t_linhas || !t_grade || l != feita_l || a != feita_a || linha != feita_linha || filtro_atual != feito_filtro) {
    if (t_linhas) SDL_DestroyTexture(t_linhas);
    if (t_grade) SDL_DestroyTexture(t_grade);
    t_linhas = textura(1, a, SDL_TEXTUREACCESS_STATIC, false);
    t_grade = textura(l, 1, SDL_TEXTUREACCESS_STATIC, false);
    uint32_t* p = malloc((size_t)(l > a ? l : a) * 4);
    if (!t_linhas || !t_grade || !p) { free(p); return; }
    /* onda suave, para nao formar faixas quando a linha nao tem um numero inteiro de pixels; some na janela pequena demais */
    float forca = (filtro_atual == F_TUBO ? 0.42f : 0.34f) * SDL_clamp((linha - 2) / 1.2f, 0, 1);
    for (int y = 0; y < a; y++) {
      uint32_t v = (uint32_t)(255 * (1 - forca * (0.5f + 0.5f * cosf(6.2831853f * (y + 0.5f) / linha))) + 0.5f);
      p[y] = 0xff000000u | v * 0x010101u;
    }
    SDL_UpdateTexture(t_linhas, NULL, p, 4);
    int fio = SDL_max(1, (int)roundf(esc / 1.5f)); /* fosforo vermelho, verde e azul */
    for (int x = 0; x < l; x++) p[x] = 0xffd8d8d8u | 0xffu << (16 - 8 * (x / fio % 3));
    SDL_UpdateTexture(t_grade, NULL, p, l * 4);
    free(p);
    SDL_SetTextureBlendMode(t_linhas, SDL_BLENDMODE_MOD);
    SDL_SetTextureBlendMode(t_grade, SDL_BLENDMODE_MOD);
    feita_l = l; feita_a = a; feita_linha = linha; feito_filtro = filtro_atual;
  }
  SDL_RenderCopyF(R, t_linhas, NULL, &d);
  if (filtro_atual != F_TUBO) return;
  SDL_RenderCopyF(R, t_grade, NULL, &d);
  /* a luz que vaza em volta do que e claro: o desfoque que os paineis ja usam, somado */
  SDL_Rect corte = { (int)d.x, (int)d.y, l, a }, q = { 0, 0, peq_l, PEQ_A };
  SDL_FRect tudo = { 0, 0, tela_l * esc, 720 * esc };
  SDL_RenderSetClipRect(R, &corte);
  SDL_SetTextureBlendMode(t_forte, SDL_BLENDMODE_ADD);
  SDL_SetTextureAlphaMod(t_forte, 46);
  SDL_RenderCopyF(R, t_forte, &q, &tudo);
  SDL_SetTextureAlphaMod(t_forte, 255);
  SDL_SetTextureBlendMode(t_forte, SDL_BLENDMODE_BLEND);
  SDL_RenderSetClipRect(R, NULL);
}

void mundo_desloca(float dx) { desloca = dx; }

/* Atras do menu a cena leva seis camadas de tela inteira (nitida, borrada, sombra, vinheta...). Ela fica pronta numa
 * textura, que so e refeita quando a paisagem ou a abertura do menu mudam; nos outros quadros, uma copia basta. */
static SDL_Texture* t_guardado;
static struct { int l, a, filtro, cores; float d, desloca; bool vale; } guardado;

bool mundo_repete(float d) {
  int l, a;
  SDL_GetRendererOutputSize(R, &l, &a);
  if (!guardado.vale || !t_guardado || pequena_de != DE_MUNDO || guardado.l != l || guardado.a != a || guardado.d != d ||
      guardado.desloca != desloca || guardado.filtro != filtro_atual || guardado.cores != cores_atual) return false;
  SDL_RenderCopy(R, t_guardado, NULL, NULL);
  return true;
}

void mundo_guarda(const Quadro* q, float d) {
  int l, a, tl = 0, ta = 0;
  SDL_GetRendererOutputSize(R, &l, &a);
  /* borrada como esta, a cena nao perde nada em 720 linhas; sem placa, no tamanho da tela, porque ampliar sai caro */
  float reduz = na_placa && a > 720 ? 720.0f / a : 1, e = esc;
  int gl = (int)(l * reduz), ga = (int)(a * reduz);
  if (t_guardado) SDL_QueryTexture(t_guardado, NULL, NULL, &tl, &ta);
  if (tl != gl || ta != ga) {
    if (t_guardado) SDL_DestroyTexture(t_guardado);
    if ((t_guardado = textura(gl, ga, SDL_TEXTUREACCESS_TARGET, true))) SDL_SetTextureBlendMode(t_guardado, SDL_BLENDMODE_NONE);
  }
  mundo_atualiza(q);
  if (d <= 0 || !t_guardado) { mundo_desenha(d, false); return; }
  destino = t_guardado;
  esc = (float)ga * e / a;
  SDL_SetRenderTarget(R, destino);
  SDL_SetRenderDrawColor(R, 0, 0, 0, 255);
  SDL_RenderClear(R);
  mundo_desenha(d, false);
  destino = NULL;
  esc = e;
  SDL_SetRenderTarget(R, destino);
  guardado.l = l; guardado.a = a; guardado.d = d; guardado.desloca = desloca; guardado.filtro = filtro_atual; guardado.cores = cores_atual;
  guardado.vale = true;
  SDL_RenderCopy(R, t_guardado, NULL, NULL);
}

static bool mundo_largo;

void mundo_atualiza(const Quadro* quadro) {
  guardado.vale = false;
  uint32_t* cor = cor_mundo;
  mundo_largo = quadro->lado > 0;
  mundo_vis = VIS_L + 2 * quadro->lado;
  if (mundo_vis > tela_l * VIS_L / 960) mundo_vis = tela_l * VIS_L / 960;
  if (sombras) memcpy(cor, quadro->px[0], sizeof cor_mundo); else filtro_cores(quadro->px[0], cor, LARGO_L * TELA_A);
  /* a mistura com os vizinhos nao pode puxar o preto da borda */
  memcpy(cor + (BORDA - 1) * LARGO_L, cor + BORDA * LARGO_L, LARGO_L * 4);
  memcpy(cor + (TELA_A - BORDA) * LARGO_L, cor + (TELA_A - BORDA - 1) * LARGO_L, LARGO_L * 4);
  sobe_cena(0, cor, LARGO_L, TELA_A);
  cena_nova(DE_MUNDO);
}

void mundo_desenha(float d, bool inteiro) {
  float vis = inteiro && !mundo_largo ? TELA_L : mundo_vis, larg = 960.0f * vis / VIS_L, lado;
  if (larg > tela_l) larg = tela_l;
  lado = (tela_l - larg) / 2;
  /* da imagem ja ampliada 4 vezes sai o pedaco do meio, em quartos de coluna */
  int corte = 2 * (int)roundf(vis * 2);
  SDL_Rect visivel = { 0, BORDA, LARGO_L, VIS_A }, ampla = { 0, 0, LARGO_L * 4, VIS_A * 4 };
  SDL_Rect nitida = { (LARGO_L * 4 - corte) / 2, 0, corte, VIS_A * 4 }, fina = { nitida.x, BORDA * 4, corte, VIS_A * 4 };
  bool lisa = filtro_atual == F_CONTORNO && !sombras && t_fino;
  SDL_Rect q = { 0, 0, peq_l, PEQ_A };
  SDL_FRect tudo = { 0, 0, tela_l * esc, 720 * esc }, meio = { roundf((lado + desloca) * esc), 0, roundf(larg * esc), roundf(720 * esc) };
  /* ampliacao inteira sem filtro e depois reducao suave: pixels nitidos e do mesmo tamanho */
  if (!lisa) amplia(cena[0], &visivel, t_nitido, &ampla);
  if (lado > 0 || desloca != 0) {
    pede_forte();
    SDL_SetTextureAlphaMod(t_forte, 255);
    SDL_RenderCopyF(R, t_forte, &q, &tudo);
    caixa(0, 0, lado + desloca, 720, alfa(0xff04050cu, 0.62f - 0.5f * d));
    caixa(tela_l - lado + desloca, 0, lado - desloca, 720, alfa(0xff04050cu, 0.62f - 0.5f * d));
  }
  SDL_RenderCopyF(R, lisa ? t_fino : t_nitido, lisa ? &fina : &nitida, &meio);
  linhas_de_tv(meio, 720 * esc / VIS_A);
  if (d <= 0) return;
  pede_leve();
  SDL_SetTextureAlphaMod(t_leve, (uint8_t)(150 * d));
  SDL_RenderCopyF(R, t_leve, &q, &tudo);
  caixa(0, 0, tela_l, 720, alfa(0xff070919u, 0.16f * d));
  SDL_SetTextureAlphaMod(t_vinheta, (uint8_t)(255 * d));
  SDL_RenderCopyF(R, t_vinheta, NULL, &tudo);
}

/* ---- a pintura do menu inicial ---- */

static void luz(float x, float y, float raio, uint8_t r, uint8_t g, uint8_t b, float forca) {
  if (!t_brilho || forca <= 0) return;
  SDL_FRect d = { (x - raio) * esc, (y - raio) * esc, 2 * raio * esc, 2 * raio * esc };
  SDL_SetTextureColorMod(t_brilho, r, g, b);
  SDL_SetTextureAlphaMod(t_brilho, (uint8_t)(255 * (forca > 1 ? 1 : forca)));
  SDL_RenderCopyF(R, t_brilho, NULL, &d);
}

static float sorte(int n) { uint32_t v = (uint32_t)n * 2654435761u; v = (v ^ v >> 15) * 2246822519u; return (float)((v ^ v >> 13) & 0xffff) / 65536; }

/* tres distancias: os flocos de longe sao miudos e lentos */
static void neve(float t) {
  for (int i = 0; i < 260; i++) {
    int longe = i % 13 < 7 ? 2 : i % 13 < 11 ? 1 : 0;
    float raio = (longe == 2 ? 1.5f : longe == 1 ? 2.6f : 4.6f) * (0.8f + 0.5f * sorte(i * 4)), cai = (longe == 2 ? 26 : longe == 1 ? 46 : 84) * (0.8f + 0.4f * sorte(i * 4 + 1));
    float larg = tela_l + 40, x = sorte(i * 4 + 2) * larg - t * cai * 0.45f + 9 * sinf(t * (0.5f + sorte(i * 4 + 1)) + i), y = fmodf(sorte(i * 4 + 3) * 740 + t * cai, 740) - 10;
    x = fmodf(x, larg);
    luz((x < 0 ? x + larg : x) - 20, y, raio, 214, 226, 255, longe == 2 ? 0.75f : longe == 1 ? 0.9f : 0.65f);
  }
}

bool pintura_desenha(float d) {
  if (!f_fundo.t) return false;
  /* cobre a tela com uma sobra, por onde a imagem passeia devagar; o que nao cabe sai do ceu e da esquerda */
  float t = SDL_GetTicks() / 1000.0f, kx = tela_l / f_fundo.l, ky = 720.0f / f_fundo.a, k = (kx > ky ? kx : ky) * 1.035f;
  float l = f_fundo.l * k, a = f_fundo.a * k, folga = (tela_l < l / 1.034f ? l / 1.035f : tela_l) * 0.035f;
  float x = tela_l - l + folga * (0.5f - 0.5f * cosf(t * 0.07f)), y = (720 - a) * (0.7f + 0.3f * sinf(t * 0.05f));
  pintura_onde = (SDL_FRect){ x, y, l, a };
  cena_nova(DE_PINTURA);
  SDL_Rect q = { 0, 0, peq_l, PEQ_A };
  SDL_FRect onde = { x * esc, y * esc, l * esc, a * esc }, tudo = { 0, 0, tela_l * esc, 720 * esc };
  SDL_RenderCopyF(R, f_fundo.t, NULL, &onde);
  /* o cristal da mina respira; farois e fornalhas tremem. Lugares em pixels da pintura */
  static const struct { short x, y, raio; uint8_t r, g, b; float ritmo; } foco[] = {
    { 1040, 300, 150, 96, 70, 235, 0.7f }, { 1010, 385, 90, 60, 110, 235, 0.9f }, { 1064, 470, 34, 255, 190, 90, 5 }, { 1137, 527, 30, 255, 140, 50, 7 },
    { 882, 480, 24, 255, 190, 90, 6 }, { 924, 514, 18, 255, 140, 50, 8 }, { 762, 492, 18, 255, 190, 90, 5.5f }, { 815, 378, 60, 255, 150, 60, 1.3f }, { 1130, 385, 60, 255, 150, 60, 1.1f } };
  for (size_t i = 0; i < SDL_arraysize(foco); i++)
    luz(x + foco[i].x * k, y + foco[i].y * k, foco[i].raio * k, foco[i].r, foco[i].g, foco[i].b, 0.3f + 0.13f * sinf(t * foco[i].ritmo + i) + 0.07f * sinf(t * foco[i].ritmo * 2.7f + 2 * i));
  neve(t);
  if (d <= 0) return true;
  pede_leve();
  SDL_SetTextureAlphaMod(t_leve, (uint8_t)(150 * d));
  SDL_RenderCopyF(R, t_leve, &q, &tudo);
  caixa(0, 0, tela_l, 720, alfa(0xff070919u, 0.16f * d));
  SDL_SetTextureAlphaMod(t_vinheta, (uint8_t)(255 * d));
  SDL_RenderCopyF(R, t_vinheta, NULL, &tudo);
  return true;
}

SDL_Renderer* tela_quem_desenha(void) { return R; }
float tela_por_unidade(void) { return esc; }

/* ---- arena ---- */

float arena_x(float x) { return tela_l / 2 + (x - TELA_L / 2) * arena_escala(); }
float arena_y(float y) { return (y - ARENA_Y) * arena_escala(); }
float arena_escala(void) {
  float a = (720 - 78) / (float)ARENA_A, b = tela_l / TELA_L;
  if (largo_quer && tela_l / 4 > TELA_L + 8) a = 4; /* tela larga: o mesmo tamanho do campo, com mais arena dos lados */
  return a < b ? a : b;
}

static float comp_l(void) { float l = tela_l / arena_escala(); return l > COMP_L ? COMP_L : l; }

void arena_atualiza(void) {
  for (int y = 0; y < COMP_A; y++) {
    bool dentro = y < ARENA_A;
    int o = ARENA_Y + (dentro ? y : 2 * ARENA_A - 1 - y);
    uint32_t* d = composta + y * COMP_L;
    memcpy(d, dentro ? nucleo_arena[o] : nucleo_chao[o], COMP_L * 4);
  }
  if (!sombras) filtro_cores(composta, composta, COMP_L * COMP_A);
  sobe_cena(1, composta, COMP_L, COMP_A);
  cena_nova(DE_ARENA);
}

void arena_desenha(void) {
  float e = arena_escala(), l = comp_l();
  bool lisa = filtro_atual == F_CONTORNO && !sombras && t_fino;
  if (!lisa) amplia(cena[1], NULL, t_arena_nitida, NULL);
  SDL_Rect o = { (int)roundf((COMP_L - l) / 2 * 4), 0, (int)roundf(l * 4), COMP_A * 4 };
  SDL_FRect d = ret((tela_l - l * e) / 2, 0, l * e, COMP_A * e);
  SDL_RenderCopyF(R, lisa ? t_fino : t_arena_nitida, &o, &d);
  if (d.h > 720 * esc) d.h = roundf(720 * esc);
  linhas_de_tv(d, e * esc);
  float lado = arena_x(0), pe = arena_y(ARENA_Y + ARENA_A);
  degrade(0, 0, lado, 720, 0x80040610u, 0x00040610u, true);
  degrade(tela_l - lado, 0, lado, 720, 0x00040610u, 0x80040610u, true);
  degrade(0, pe - 90, tela_l, 90, 0x00060818u, 0x66060818u, false);
  degrade(0, pe, tela_l, 720 - pe, 0x66060818u, 0xd8060818u, false);
}

void recorte_original(const uint32_t* argb, SDL_Rect o, float x, float y, float l, float a, float op) {
  SDL_UpdateTexture(t_jogo, NULL, argb, TELA_L * 4);
  SDL_FRect d = ret(x, y, l, a);
  SDL_SetTextureAlphaMod(t_jogo, (uint8_t)(255 * op));
  SDL_RenderCopyF(R, t_jogo, &o, &d);
  SDL_SetTextureAlphaMod(t_jogo, 255);
}

void imagem_original(const uint32_t* argb, float x, float y, float l, float a, float op) {
  static uint32_t dobro[TELA_L * TELA_A * 4];
  for (int j = 0; j < TELA_A * 2; j++) for (int i = 0; i < TELA_L * 2; i++) dobro[j * TELA_L * 2 + i] = argb[j / 2 * TELA_L + i / 2];
  SDL_UpdateTexture(t_original, NULL, dobro, TELA_L * 8);
  SDL_FRect d = ret(x, y, l, a);
  SDL_SetTextureAlphaMod(t_original, (uint8_t)(255 * op));
  static const SDL_Rect miolo = { 0, 2 * BORDA, 2 * TELA_L, 2 * VIS_A }; /* a mao do cursor usa a borda dos lados */
  SDL_RenderCopyF(R, t_original, &miolo, &d);
}

void tela_esquece_retratos(void) {
  for (size_t i = 0; i < SDL_arraysize(t_retrato); i++) { if (t_retrato[i]) SDL_DestroyTexture(t_retrato[i]); t_retrato[i] = NULL; }
}

bool retrato_pintado(int n) {
  if (n < 0 || n > 18 || !f_retratos.px) return false;
  int l = f_retratos.l / ROSTO_COLUNAS, a = f_retratos.a / ROSTO_LINHAS;
  return f_retratos.px[(n / ROSTO_COLUNAS * a + a / 2) * f_retratos.l + n % ROSTO_COLUNAS * l + l / 2] >> 24;
}

void rosto_desenha(int n, float x, float y, float l, float a, float op) {
  if (!retrato_pintado(n)) return;
  SDL_FRect d = ret(x, y, l, a);
  int dl = (int)d.w, da = (int)d.h, k = 0;
  for (int i = 0; i < (int)SDL_arraysize(rosto_t); i++) {
    if (rosto_t[i].t && rosto_t[i].n == n && rosto_t[i].l == dl && rosto_t[i].a == da) { k = i; break; }
    if (!rosto_t[i].t || (rosto_t[k].t && rosto_t[i].uso < rosto_t[k].uso)) k = i;
  }
  if (!rosto_t[k].t || rosto_t[k].n != n || rosto_t[k].l != dl || rosto_t[k].a != da) {
    /* o maior recorte do meio com a proporcao pedida */
    int cl = f_retratos.l / ROSTO_COLUNAS, ca = f_retratos.a / ROSTO_LINHAS, ol = cl, oa = ca;
    if ((float)dl / da < (float)cl / ca) ol = SDL_max(1, ca * dl / da); else oa = SDL_max(1, cl * da / dl);
    if (rosto_t[k].t) SDL_DestroyTexture(rosto_t[k].t);
    rosto_t[k].t = reduzida(&f_retratos, (SDL_Rect){ n % ROSTO_COLUNAS * cl + (cl - ol) / 2, n / ROSTO_COLUNAS * ca + (ca - oa) / 2, ol, oa }, dl, da);
    rosto_t[k].n = n; rosto_t[k].l = dl; rosto_t[k].a = da;
  }
  if (!rosto_t[k].t) return;
  rosto_t[k].uso = ++rosto_uso;
  SDL_SetTextureAlphaMod(rosto_t[k].t, (uint8_t)(255 * op));
  SDL_RenderCopyF(R, rosto_t[k].t, NULL, &d);
}

void retrato_desenha(int n, float x, float y, float lado, float op) {
  if (n < 0 || n > 18) return;
  if (retrato_pintado(n)) { rosto_desenha(n, x, y, lado, lado, op); return; }
  if (!t_retrato[n]) {
    uint32_t p[1600];
    retrato(n, p);
    t_retrato[n] = textura(40, 40, SDL_TEXTUREACCESS_STATIC, false);
    if (!t_retrato[n]) return;
    SDL_UpdateTexture(t_retrato[n], NULL, p, 160);
  }
  SDL_FRect d = ret(x, y, lado, lado);
  SDL_SetTextureAlphaMod(t_retrato[n], (uint8_t)(255 * op));
  SDL_RenderCopyF(R, t_retrato[n], NULL, &d);
}
