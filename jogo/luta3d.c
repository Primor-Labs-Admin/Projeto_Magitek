#include "luta3d.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dados.h"
#include "linha.h"
#include "nucleo.h"
#include "png.h"
#include "sons.h"
#include "tela.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#define PL_MPEG_IMPLEMENTATION
#include "externo/pl_mpeg.h"
#pragma GCC diagnostic pop

bool modo_magitek = true;
static char pasta[1000];
static bool tem_luta, tem_abertura;

static int par(int a) { return ram[a] | ram[a + 1] << 8; }
static bool existe(const char* nome) {
  char c[1100];
  snprintf(c, sizeof c, "%s/%s", pasta, nome);
  FILE* f = fopen(c, "rb");
  if (f) fclose(f);
  return f != NULL;
}
void luta3d_prepara(const char* p) {
  snprintf(pasta, sizeof pasta, "%s", p);
  tem_luta = (existe("espera.mpg") && existe("concha.mpg")) || existe("partes/whelk-espera.mpg");
  tem_abertura = existe("abertura.mpg");
}
bool luta3d_tem(void) { return tem_luta || tem_abertura; }

/* ---- filme: 24 quadros por segundo, sempre para a frente ---- */

typedef struct { plm_t* p; SDL_Texture* t; int l, a, quadro; bool acabou; } Filme;

static void fecha(Filme* f) { if (f->p) plm_destroy(f->p); if (f->t) SDL_DestroyTexture(f->t); memset(f, 0, sizeof *f); }

static bool poe_quadro(Filme* f) {
  plm_frame_t* q = plm_decode_video(f->p);
  if (!q) { f->acabou = true; return false; }
  if (!f->t) {
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    f->l = (int)q->width; f->a = (int)q->height;
    f->t = SDL_CreateTexture(tela_quem_desenha(), SDL_PIXELFORMAT_IYUV, SDL_TEXTUREACCESS_STREAMING, (int)q->y.width, (int)q->y.height);
    if (!f->t) { f->acabou = true; return false; }
    SDL_SetTextureBlendMode(f->t, SDL_BLENDMODE_BLEND);
  }
  SDL_UpdateYUVTexture(f->t, NULL, q->y.data, (int)q->y.width, q->cb.data, (int)q->cb.width, q->cr.data, (int)q->cr.width);
  f->quadro++;
  return true;
}

static bool abre(Filme* f, const char* nome) {
  char c[1100];
  memset(f, 0, sizeof *f);
  snprintf(c, sizeof c, "%s/%s.mpg", pasta, nome);
  if (!(f->p = plm_create_with_filename(c))) return false;
  plm_set_audio_enabled(f->p, 0);
  SDL_SetYUVConversionMode(SDL_YUV_CONVERSION_BT601);
  if (poe_quadro(f)) return true;
  fecha(f);
  return false;
}

/* o quadro n (a partir de 0) na textura; os do meio so passam pelo leitor */
static void vai(Filme* f, int n) { while (f->p && !f->acabou && f->quadro <= n) poe_quadro(f); }
static void do_comeco(Filme* f) { plm_rewind(f->p); f->quadro = 0; f->acabou = false; poe_quadro(f); }

static void mostra(Filme* f, SDL_FRect d, float op) {
  if (!f->t || op <= 0) return;
  SDL_Rect o = { 0, 0, f->l, f->a };
  SDL_SetTextureAlphaMod(f->t, (uint8_t)(255 * (op > 1 ? 1 : op)));
  SDL_RenderCopyF(tela_quem_desenha(), f->t, &o, &d);
}

/* ---- a luta ---- */

#define QUADRO24(q) ((q) * 2 / 5)          /* o jogo anda a 60 */
#define TROCA 8                            /* quadros de passagem de um filme ao outro */
#define CENA_L 1720.0f                     /* medidas da cena no Blender */
#define CENA_A 720.0f

enum { TERRA, WEDGE, VICKS, CONCHA, CABECA, LUGARES };
static const char* const nome_lugar[3] = { "terra", "wedge", "vicks" };
static const float onde[LUGARES][2] = { { 1144, 237 }, { 1395, 342 }, { 1566, 397 }, { 364, 212 }, { 632, 366 } };

static Filme agora, saindo, espera[2];     /* espera: com a cabeca de fora e com ela na concha */
static enum { PARADA, CLIPE, FIM } fase;
static bool ativa, cabeca, vencida;
static int passo, troca, bate, espera_q;   /* bate: em que quadro do filme o golpe acerta */
static int pv[10];
static struct { int quem, valor, idade; bool cura, dono; int solto; } numero[8];
static int numeros;

/* ---- as outras lutas de Narshe: a equipe e o cenario sao filme, sem ninguem do outro lado; cada inimigo e uma peca solta (.cam, feita por empacota_lutas.py) ---- */

enum { ESPERA_I, ATAQUE, ESPECIAL, DOR, DERROTA, ACOES };
typedef struct { uint8_t* d; size_t n; int alto, de[ACOES], quantos[ACOES], quadros; const uint8_t* tabela; } Pecas;
static const struct { int id; const char* nome; bool mina; int bate[2]; } tipos[] = { { 0x000, "guarda", false, { 16, 28 } }, { 0x019, "lobo", false, { 16, 25 } }, { 0x01b, "mamute", false, { 19, 33 } },
  { 0x013, "rato", true, { 16, 28 } }, { 0x04d, "cobrador", true, { 16, 28 } }, { 0x046, "vaporita", true, { 16, 29 } } };
#define TIPOS (int)SDL_arraysize(tipos)
static Pecas pecas[TIPOS];
typedef struct { int m, tipo, acao, passo, quadro, claro, l, a; bool caiu, sumiu; float x, y, e, op; SDL_Texture* t; } Inimigo;
static Inimigo inimigo[6];
static int inimigos, agindo = -1;          /* agindo: o inimigo que ataca agora */
static char palco;                         /* 0: a luta do Whelk; v: vila; m: mina */
static bool baniu;                         /* o ultimo golpe foi o Banimento: quem sai nao cai, some */
static Filme brilho;                       /* so a luz do golpe, somada por cima dos inimigos */

static int32_t int_de(const uint8_t* p) { int32_t v; memcpy(&v, p, 4); return v; }
static void larga_pecas(void) {
  for (int i = 0; i < inimigos; i++) if (inimigo[i].t) SDL_DestroyTexture(inimigo[i].t);
  memset(inimigo, 0, sizeof inimigo);
  for (int i = 0; i < TIPOS; i++) { free(pecas[i].d); memset(&pecas[i], 0, sizeof pecas[i]); }
  inimigos = 0; agindo = -1; palco = 0; baniu = false;
  fecha(&brilho);
}
static bool le_pecas(int q) {
  static const char* const nome[ACOES] = { "espera", "ataque", "especial", "dor", "derrota" };
  Pecas* p = &pecas[q];
  if (p->d) return true;
  char c[1100];
  snprintf(c, sizeof c, "%s/%s.cam", pasta, tipos[q].nome);
  FILE* f = fopen(c, "rb");
  if (!f) return false;
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  rewind(f);
  uint8_t* d = n > 16 ? malloc((size_t)n) : NULL;
  bool bom = d && fread(d, 1, (size_t)n, f) == (size_t)n && !memcmp(d, "CAM1", 4);
  fclose(f);
  int na = bom ? int_de(d + 4) : 0, nq = bom ? int_de(d + 8) : 0;
  bom = bom && na == ACOES && nq > 0 && nq < 4096 && 16 + (long)na * 20 + (long)nq * 24 <= n;
  if (bom) {
    p->alto = int_de(d + 12); p->quadros = nq; p->tabela = d + 16 + na * 20;
    for (int i = 0; i < na; i++) {
      const uint8_t* a = d + 16 + i * 20;
      p->de[i] = int_de(a + 12); p->quantos[i] = int_de(a + 16);
      bom = bom && !strncmp((const char*)a, nome[i], 12) && p->de[i] >= 0 && p->quantos[i] > 0 && p->quantos[i] <= nq && p->de[i] <= nq - p->quantos[i];
    }
    for (int i = 0; i < nq; i++) { int o = int_de(p->tabela + i * 24 + 16), t = int_de(p->tabela + i * 24 + 20); bom = bom && o > 0 && t > 0 && t <= n && o <= n - t; }
  }
  if (!bom) { fprintf(stderr, "luta 3D: %s.cam nao serve\n", tipos[q].nome); free(d); memset(p, 0, sizeof *p); return false; }
  p->d = d; p->n = (size_t)n;
  return true;
}

static bool vivo(int m) { return ram[0x3aa8 + 2 * m] & 1 && par(0x3bfc + 2 * m) > 0 && !(ram[0x3eec + 2 * m] & 0x80); }
static Inimigo* do_lugar(int m) { for (int i = 0; i < inimigos; i++) if (inimigo[i].m == m) return &inimigo[i]; return NULL; }
static void faz(Inimigo* q, int acao) { q->acao = acao; q->passo = 0; }

/* so entra se todos os monstros da formacao tem peca. Os lugares: ponto do pe na cena e o tamanho ali (x, y, escala), de tras para a frente */
static bool monta_grupo(void) {
  static const float onde_i[6][6][3] = { { { 533, 527, .99f } }, { { 676, 453, .89f }, { 372, 585, 1.07f } }, { { 470, 436, .88f }, { 690, 512, .97f }, { 335, 618, 1.11f } },
    { { 650, 438, .88f }, { 400, 452, .90f }, { 752, 580, 1.05f }, { 335, 632, 1.12f } }, { { 715, 442, .88f }, { 402, 464, .91f }, { 560, 520, .98f }, { 700, 600, 1.08f }, { 327, 628, 1.12f } },
    { { 715, 442, .88f }, { 540, 442, .88f }, { 370, 464, .91f }, { 720, 575, 1.05f }, { 530, 600, 1.08f }, { 320, 628, 1.12f } } };
  int n = 0, tipo[6], slot[6];
  bool mina = false;
  for (int m = 0; m < 6; m++) {
    int id = par(0x2001 + 2 * m), q = 0;
    if (id == 0xffff) continue;
    while (q < TIPOS && tipos[q].id != id) q++;
    if (q == TIPOS || !vivo(m)) return false;
    slot[n] = m; tipo[n++] = q; mina |= tipos[q].mina;
  }
  if (!n) return false;
  char c[40];
  snprintf(c, sizeof c, "%c-espera", mina ? 'm' : 'v');
  abre(&espera[0], c);                     /* so para quem nao tem as partes */
  for (int i = 0; i < n; i++) {
    Inimigo* q = &inimigo[i];
    memset(q, 0, sizeof *q);
    inimigos = i + 1;
    q->m = slot[i]; q->tipo = tipo[i]; q->quadro = -1; q->op = 1; q->passo = i * 43; q->x = onde_i[n - 1][i][0]; q->y = onde_i[n - 1][i][1]; q->e = onde_i[n - 1][i][2];
    q->t = le_pecas(tipo[i]) ? SDL_CreateTexture(tela_quem_desenha(), SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 800, 480) : NULL;
    if (!q->t) { larga_pecas(); fecha(&espera[0]); return false; }
  }
  palco = mina ? 'm' : 'v';
  return true;
}

static void passa_inimigos(void) {
  for (int i = 0; i < inimigos; i++) {
    Inimigo* q = &inimigo[i];
    int k = pecas[q->tipo].quantos[q->acao];
    q->passo++;
    if (q->claro) q->claro--;
    if (q->sumiu) { q->op -= 0.03f; if (q->op < 0) q->op = 0; continue; }
    if (q->passo * 2 / 5 < k) continue;
    if (q->acao == DERROTA) { q->op -= 0.03f; if (q->op < 0) q->op = 0; }
    else if (q->acao == ESPERA_I) q->passo = 0;
    else faz(q, ESPERA_I);
  }
}

static void desenha_inimigos(float k, float x0, float e) {
  for (int i = 0; i < inimigos; i++) {
    Inimigo* q = &inimigo[i];
    const Pecas* p = &pecas[q->tipo];
    int n = q->passo * 2 / 5, d = p->quantos[q->acao];
    if (q->op <= 0) continue;
    n = p->de[q->acao] + (n < d ? n : d - 1);
    const uint8_t* f = p->tabela + n * 24;
    if (n != q->quadro) {
      uint32_t* px = png_le(p->d + int_de(f + 16), (size_t)int_de(f + 20), &q->l, &q->a);
      if (px && q->l <= 800 && q->a <= 480) { SDL_Rect r = { 0, 0, q->l, q->a }; SDL_UpdateTexture(q->t, &r, px, q->l * 4); q->quadro = n; }
      free(px);
    }
    if (q->quadro < 0) continue;
    f = p->tabela + q->quadro * 24;
    SDL_Rect o = { 0, 0, q->l, q->a };
    SDL_FRect b = { (x0 + (q->x + int_de(f) * q->e) * k) * e, (q->y + int_de(f + 4) * q->e) * k * e, q->l * q->e * k * e, q->a * q->e * k * e };
    SDL_SetTextureBlendMode(q->t, SDL_BLENDMODE_BLEND);
    SDL_SetTextureAlphaMod(q->t, (uint8_t)(255 * q->op));
    SDL_RenderCopyF(tela_quem_desenha(), q->t, &o, &b);
    if (q->claro) { /* o golpe acertou: um clarao que passa */
      SDL_SetTextureBlendMode(q->t, SDL_BLENDMODE_ADD);
      SDL_SetTextureAlphaMod(q->t, (uint8_t)(q->claro * 14));
      SDL_RenderCopyF(tela_quem_desenha(), q->t, &o, &b);
    }
  }
}

static int lugar_de(int quem) { /* quem: 0 a 3 equipe, 4 a 9 monstros */
  if (quem >= 4) return quem == 5 ? CABECA : CONCHA;
  int ator = ram[0x3ed8 + 2 * quem];
  return ator == 0x20 ? WEDGE : ator == 0x21 ? VICKS : TERRA;
}

static bool equipe_certa(void) {
  bool tem[3] = { false };
  for (int i = 0; i < 4; i++) if (ram[0x2eae + 32 * i] != 0xff && par(0x3c1c + 2 * i)) {
    int a = ram[0x3ed8 + 2 * i];
    if (a == 0) tem[0] = true; else if (a == 0x20) tem[1] = true; else if (a == 0x21) tem[2] = true; else return false;
  }
  return tem[0] && tem[1] && tem[2];
}
static bool e_esta_luta(void) { return tem_luta && par(0x2001) == 0x100 && (par(0x2003) == 0x134 || par(0x2003) == 0x135) && par(0x3bfe) && equipe_certa(); }

/* ---- a luta por partes: o fundo e uma imagem; cada pessoa e cada efeito e um filme sem fundo (partes.py, partes_filmes.py) ----
   no filme, a metade da esquerda e a cor ja multiplicada pelo recorte; a da direita e o recorte */

typedef struct { Filme f; float x, y; int l, a, n; float (*luz)[5]; } Parte;
static Parte corpo[3], acao, efeito;
static Parte whelk[2], whelk_dor;          /* parado: com a cabeca de fora e com ela na concha; e o golpe recebido */
static int whelk_claro, whelk_dor_q;
enum { DO_WHELK = 3 };                     /* acao_de, quando quem age e ele */
static int acao_de;                        /* de quem e a acao */
static struct { Parte p; int passo; bool cai; float volta; } reage[3]; /* golpe recebido, ou inconsciente: fica no ultimo quadro ate alguem o reanimar */
static struct { Parte p; int passo; bool foge; float op, x; } jeito[3]; /* defender ou fugir, enquanto durar */
static bool partes, golpe_partes;          /* a luta e por partes; o golpe de agora tambem */
static SDL_Texture* fundo;
static int fundo_l, fundo_a;

static int lugar_de(int quem);
static void larga_parte(Parte* p) { fecha(&p->f); free(p->luz); memset(p, 0, sizeof *p); }
static bool le_parte(Parte* p, const char* nome) {
  char c[1100];
  memset(p, 0, sizeof *p);
  snprintf(c, sizeof c, "%s/partes/%s.txt", pasta, nome);
  FILE* t = fopen(c, "r");
  if (!t) return false;
  bool bom = fscanf(t, "%f %f %d %d %d", &p->x, &p->y, &p->l, &p->a, &p->n) == 5 && p->n > 0 && p->n < 4096;
  if (bom && (p->luz = calloc((size_t)p->n, sizeof *p->luz)))
    for (int i = 0; i < p->n; i++) { float* v = p->luz[i]; if (fscanf(t, "%f %f %f %f %f", v, v + 1, v + 2, v + 3, v + 4) != 5) { free(p->luz); p->luz = NULL; break; } }
  fclose(t);
  snprintf(c, sizeof c, "partes/%s", nome);
  bom = bom && abre(&p->f, c) && p->f.l >= 2 * p->l && p->f.a >= p->a;
  if (!bom) larga_parte(p);
  return bom;
}
static void larga_partes(void) {
  for (int i = 0; i < 3; i++) { larga_parte(&corpo[i]); larga_parte(&reage[i].p); larga_parte(&jeito[i].p); }
  memset(jeito, 0, sizeof jeito);
  memset(reage, 0, sizeof reage);
  larga_parte(&whelk[0]); larga_parte(&whelk[1]); larga_parte(&whelk_dor);
  whelk_claro = 0;
  larga_parte(&acao); larga_parte(&efeito);
  if (fundo) SDL_DestroyTexture(fundo);
  fundo = NULL; partes = golpe_partes = false;
}
static bool monta_partes(void) {
  char c[1100];
  if (getenv("MAGITEK_PARTES") && !atoi(getenv("MAGITEK_PARTES"))) return false; /* so para comparar com os filmes inteiros */
  for (int i = 0; i < 3; i++) { snprintf(c, sizeof c, "%s-espera", nome_lugar[i]); if (!le_parte(&corpo[i], c)) { larga_partes(); return false; } }
  if (!palco && (!le_parte(&whelk[0], "whelk-espera") || !le_parte(&whelk[1], "whelk-concha"))) { larga_partes(); return false; }
  snprintf(c, sizeof c, "%s/partes/fundo-%c.png", pasta, palco ? palco : 'm');
  FILE* f = fopen(c, "rb");
  uint32_t* px = NULL;
  if (f) {
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    rewind(f);
    uint8_t* d = n > 0 ? malloc((size_t)n) : NULL;
    if (d && fread(d, 1, (size_t)n, f) == (size_t)n) px = png_le(d, (size_t)n, &fundo_l, &fundo_a);
    free(d); fclose(f);
  }
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
  if (px && (fundo = SDL_CreateTexture(tela_quem_desenha(), SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, fundo_l, fundo_a))) { SDL_UpdateTexture(fundo, NULL, px, fundo_l * 4); SDL_SetTextureBlendMode(fundo, SDL_BLENDMODE_NONE); }
  free(px);
  if (!fundo) { larga_partes(); return false; }
  return partes = true;
}
/* o quadro n de um laco */
static void gira_parte(Parte* p, int n) { n %= p->n; if (n < p->f.quadro - 1) do_comeco(&p->f); vai(&p->f, n); }

static void sente(int i, bool cai) {
  char c[40];
  if (!partes || reage[i].cai) return;
  larga_parte(&reage[i].p);
  snprintf(c, sizeof c, "%s-%s", nome_lugar[i], cai ? "cai" : "dor");
  if (le_parte(&reage[i].p, c)) { reage[i].passo = 0; reage[i].cai = cai; reage[i].volta = 0; }
}
static void passa_reacoes(void) {
  for (int i = 0; i < 3; i++) if (reage[i].p.f.p) {
    int n = QUADRO24(++reage[i].passo);
    if (n < reage[i].p.n) vai(&reage[i].p.f, n);
    else if (!reage[i].cai && !reage[i].volta) reage[i].volta = 1;
    if (reage[i].volta > 0 && (reage[i].volta -= 1.0f / TROCA) <= 0) { larga_parte(&reage[i].p); reage[i].cai = false; }
  }
}

/* quem esta defendendo ($3AA1, bit 1) ou fugindo (L e R seguros, $2F45, ou ja fora da luta, $3A39) */
static void ve_jeitos(void) {
  for (int i = 0; i < 4; i++) {
    if (ram[0x2eae + 32 * i] == 0xff || !par(0x3c1c + 2 * i)) continue;
    int d = lugar_de(i);
    bool saiu = ram[0x3a39] >> i & 1, foge = saiu || ram[0x2f45], quer = par(0x3bf4 + 2 * i) && !reage[d].cai && (foge || ram[0x3aa1 + 2 * i] & 2);
    if (golpe_partes && acao_de == d) quer = false;
    if (quer && (!jeito[d].p.f.p || jeito[d].foge != foge)) {
      char c[40];
      larga_parte(&jeito[d].p);
      snprintf(c, sizeof c, "%s-%s", nome_lugar[d], foge ? "corre" : "defesa");
      jeito[d].foge = foge; jeito[d].passo = 0; jeito[d].op = 0;
      if (!le_parte(&jeito[d].p, c)) continue;
    }
    if (!jeito[d].p.f.p) continue;
    int n = QUADRO24(++jeito[d].passo);
    if (jeito[d].foge) gira_parte(&jeito[d].p, n); else if (n < jeito[d].p.n) vai(&jeito[d].p.f, n);
    if (saiu) jeito[d].x += 9; else if (jeito[d].x > 0) jeito[d].x -= 9;
    jeito[d].op += quer ? 0.2f : -0.125f;
    if (jeito[d].op > 1) jeito[d].op = 1;
    if (jeito[d].op <= 0) { larga_parte(&jeito[d].p); jeito[d].op = 0; }
  }
}

static uint8_t byte_de(float v) { return (uint8_t)(255 * (v < 0 ? 0 : v > 1 ? 1 : v)); }
static void desenha_parte(const Parte* p, float k, float x0, float y0, float e, float op, const float* luz, float forca) {
  if (!p->f.t || op <= 0) return;
  SDL_Renderer* r = tela_quem_desenha();
  SDL_Rect cor = { 0, 0, p->l, p->a }, recorte = { p->l, 0, p->l, p->a };
  SDL_FRect d = { (x0 + p->x * k) * e, (y0 + p->y * k) * e, p->l * k * e, p->a * k * e };
  SDL_SetTextureAlphaMod(p->f.t, 255);
  SDL_SetTextureBlendMode(p->f.t, SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE_MINUS_SRC_COLOR, SDL_BLENDOPERATION_ADD, SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD));
  SDL_SetTextureColorMod(p->f.t, byte_de(op), byte_de(op), byte_de(op));
  SDL_RenderCopyF(r, p->f.t, &recorte, &d);
  SDL_SetTextureBlendMode(p->f.t, SDL_BLENDMODE_ADD);
  if (palco == 'v' && forca > 0) SDL_SetTextureColorMod(p->f.t, byte_de(0.84f * op), byte_de(0.90f * op), byte_de(op)); /* a noite da vila */
  SDL_RenderCopyF(r, p->f.t, &cor, &d);
  if (luz && forca > 0 && luz[0] + luz[1] + luz[2] > 0.02f) { /* a luz do golpe em quem esta perto */
    SDL_SetTextureColorMod(p->f.t, byte_de(luz[0] * forca * op), byte_de(luz[1] * forca * op), byte_de(luz[2] * forca * op));
    SDL_RenderCopyF(r, p->f.t, &cor, &d);
  }
}

static void larga_tudo(void) {
  larga_partes();
  fecha(&agora); fecha(&saindo); fecha(&espera[0]); fecha(&espera[1]);
  larga_pecas();
  ativa = vencida = false; fase = PARADA; numeros = 0; troca = 0;
}

static void comeca(const char* nome, int acerto) {
  char c[80];
  golpe_partes = false;
  if (partes) {
    const char* g = strchr(nome, '-') ? strchr(nome, '-') + 1 : "";
    larga_parte(&acao); larga_parte(&efeito);
    acao_de = DO_WHELK;
    for (int i = 0; i < 3; i++) if (!strncmp(nome, nome_lugar[i], strlen(nome_lugar[i]))) acao_de = i;
    if (acao_de == DO_WHELK) {
      snprintf(c, sizeof c, "whelk-%s", !strncmp(nome, "lodo", 4) ? "lodo-terra" : !strncmp(nome, "choque", 6) ? "choque" : nome);
      if (le_parte(&acao, c)) {
        snprintf(c, sizeof c, "fx-w-%s", nome);
        le_parte(&efeito, c);              /* recolher e sair nao tem efeito */
        golpe_partes = true; fase = CLIPE; passo = 0; troca = 0; bate = acerto;
        larga_parte(&whelk_dor);
        if (acerto) for (int i = 0; i < numeros; i++) if (numero[i].idade < 0) numero[i].dono = true;
        return;
      }
      if (!vencida) return;
    }
    snprintf(c, sizeof c, "%s-%s", nome_lugar[acao_de], !strcmp(g, "tek") ? "missil" : !strcmp(g, "heal") || !strcmp(g, "cure") || !strcmp(g, "confuser") || !strcmp(g, "mfire") ? "magia" : "tiro");
    if (le_parte(&acao, c)) {
      snprintf(c, sizeof c, "fx-%s", nome);
      if (le_parte(&efeito, c)) {
        fecha(&brilho); fecha(&saindo); agindo = -1;
        golpe_partes = true; fase = CLIPE; passo = 0; troca = 0; bate = acerto;
        if (acerto) for (int i = 0; i < numeros; i++) if (numero[i].idade < 0) numero[i].dono = true;
        return;
      }
      larga_parte(&acao);
    }
  }
  if (palco) snprintf(c, sizeof c, "%c-%s", palco, nome);
  else snprintf(c, sizeof c, "%s%s", !cabeca && strchr(nome, '-') && strncmp(nome, "choque", 6) && strncmp(nome, "golpe", 5) && strncmp(nome, "lodo", 4) ? "c-" : "", nome);
  Filme novo;
  if (!abre(&novo, c) && (palco || !abre(&novo, nome))) return;
  if (palco) { fecha(&brilho); agindo = -1; snprintf(c, sizeof c, "%c-%s-fx", palco, nome); if (abre(&brilho, c)) SDL_SetTextureBlendMode(brilho.t, SDL_BLENDMODE_ADD); }
  fecha(&saindo);
  if (fase != PARADA) saindo = agora;      /* senao, quem sai e a espera, que continua aberta */
  agora = novo;
  fase = CLIPE; passo = 0; troca = TROCA; bate = acerto;
  /* o jogo tira a vida antes de mostrar o golpe: os numeros a espera sao deste */
  if (acerto) for (int i = 0; i < numeros; i++) if (numero[i].idade < 0) numero[i].dono = true;
}

bool luta3d_ativa(void) { return ativa; }
bool luta3d_ocupada(void) { return ativa && fase == CLIPE; }

void luta3d_golpe(int quem, int comando, int golpe, int na_equipe, int nos_monstros) {
  static const struct { int golpe; const char* nome; int bate; } lista[] = { { 0x83, "fire", 50 }, { 0x84, "bolt", 54 }, { 0x85, "ice", 70 }, { 0x86, "bio", 74 },
    { 0x87, "heal", 58 }, { 0x88, "confuser", 90 }, { 0x89, "xfer", 90 }, { 0x8a, "tek", 48 }, { 0x2d, "cure", 70 }, { 0x00, "mfire", 60 } };
  char c[64];
  (void)nos_monstros;
  if (!ativa) return;
  int alvo = -1, quantos = 0;
  for (int i = 0; i < 4; i++) if (na_equipe >> i & 1) { alvo = lugar_de(i); quantos++; }
  if (quem < 4) {
    if (comando != 0x1d && comando != 0x02) return;
    baniu = golpe == 0x89;
    for (size_t i = 0; i < SDL_arraysize(lista); i++) if (lista[i].golpe == golpe) {
      snprintf(c, sizeof c, "%s-%s", nome_lugar[lugar_de(quem)], lista[i].nome);
      comeca(c, lista[i].bate);
    }
  } else if (palco) {
    Inimigo* q = do_lugar(quem - 4);
    if (!q || q->caiu) return;
    faz(q, comando == 0 ? ATAQUE : ESPECIAL);
    golpe_partes = false;
    agindo = (int)(q - inimigo); fase = CLIPE; passo = 0; bate = tipos[q->tipo].bate[comando != 0];
    for (int i = 0; i < numeros; i++) if (numero[i].idade < 0) numero[i].dono = true;
  } else if (alvo >= 0) {
    if (golpe == 0xb8) { if (quantos > 1) snprintf(c, sizeof c, "choque"); else snprintf(c, sizeof c, "choque-%s", nome_lugar[alvo]); comeca(c, 32); }
    else if (comando == 0) { snprintf(c, sizeof c, "golpe-%s", nome_lugar[alvo]); comeca(c, 21); }
    else { snprintf(c, sizeof c, "lodo-%s", nome_lugar[alvo]); comeca(c, 35); }
  }
}

static void conta_dano(void) {
  for (int i = 0; i < 10; i++) { /* 0 a 3 equipe, 4 a 9 monstros */
    int v = par(0x3bf4 + 2 * i);
    if (!palco && (i == 3 || i > 5)) continue;
    if (v != pv[i] && numeros < 8) {
      numero[numeros].quem = i; numero[numeros].valor = abs(pv[i] - v);
      numero[numeros].cura = v > pv[i]; numero[numeros].dono = false; numero[numeros].solto = 0; numero[numeros++].idade = -1;
    }
    pv[i] = v;
  }
}

/* o tempo da cena; anda tambem com o jogo parado */
void luta3d_passa(void) {
  if (!ativa) return;
  if (troca) troca--; else fecha(&saindo);
  espera_q++;
  if (palco) passa_inimigos();
  if (partes) for (int i = 0; i < 3; i++) gira_parte(&corpo[i], QUADRO24(espera_q));
  if (partes) { passa_reacoes(); ve_jeitos(); }
  if (whelk[0].f.p) gira_parte(&whelk[!cabeca], QUADRO24(espera_q));
  if (whelk_claro) whelk_claro--;
  if (whelk_dor.f.p) { int n = QUADRO24(++whelk_dor_q); if (n < whelk_dor.n) vai(&whelk_dor.f, n); else larga_parte(&whelk_dor); }
  if (fase == CLIPE && golpe_partes) {
    int n = QUADRO24(++passo);
    if (n >= (efeito.n > acao.n || acao_de != DO_WHELK ? efeito.n : acao.n)) {
      if (vencida) fase = FIM;             /* ele ja sumiu */
      else { larga_parte(&acao); golpe_partes = false; fase = PARADA; }
      larga_parte(&efeito);
    }
    else { if (n < efeito.n) vai(&efeito.f, n); if (n < acao.n) vai(&acao.f, n); }
  } else if (fase == CLIPE && agindo >= 0) {
    if (QUADRO24(++passo) >= pecas[inimigo[agindo].tipo].quantos[inimigo[agindo].acao == ESPERA_I ? ATAQUE : inimigo[agindo].acao] || inimigo[agindo].acao == ESPERA_I) { fase = PARADA; agindo = -1; }
  } else if (fase == CLIPE) {
    vai(&agora, QUADRO24(++passo));
    if (brilho.p) { vai(&brilho, QUADRO24(passo)); if (brilho.acabou) fecha(&brilho); }
    if (agora.acabou) {
      if (vencida) fase = FIM;             /* fica no ultimo quadro, so a mina */
      else { fecha(&saindo); saindo = agora; memset(&agora, 0, sizeof agora); fase = PARADA; troca = TROCA; espera_q = 0; do_comeco(&espera[!cabeca]); }
    }
  }
  if (!partes && (fase == PARADA || agindo >= 0)) {
    Filme* e = &espera[!cabeca];
    vai(e, QUADRO24(espera_q));
    if (e->acabou) { do_comeco(e); espera_q = 0; }
  }
  for (int i = 0; i < numeros; i++) {
    if (numero[i].idade >= 0) numero[i].idade++;
    else if (numero[i].dono ? fase != CLIPE || QUADRO24(passo) >= bate : fase != CLIPE && ++numero[i].solto > 90) { /* sem golpe nenhum (veneno): sai sozinho */
      numero[i].idade = 0;
      Inimigo* q = numero[i].quem >= 4 && !numero[i].cura ? do_lugar(numero[i].quem - 4) : NULL;
      if (numero[i].quem < 4 && !numero[i].cura && numero[i].valor) sente(lugar_de(numero[i].quem), par(0x3bf4 + 2 * numero[i].quem) == 0);
      if (whelk[0].f.p && numero[i].quem >= 4 && !numero[i].cura && numero[i].valor) {
        whelk_claro = 10;
        if (acao_de != DO_WHELK || !golpe_partes) { larga_parte(&whelk_dor); if (le_parte(&whelk_dor, cabeca ? "whelk-dor" : "whelk-dorc")) whelk_dor_q = 0; }
      }
      if (palco && q && !q->caiu) { q->claro = 10; if (q->acao == ESPERA_I) faz(q, DOR); }
    }
  }
  while (numeros && numero[0].idade > 64) memmove(numero, numero + 1, (size_t)--numeros * sizeof *numero);
}

void luta3d_depois(bool em_batalha) {
  if (!em_batalha || !modo_magitek) { if (ativa) larga_tudo(); return; }
  if (!ativa) {
    if (e_esta_luta()) { if (abre(&espera[0], "espera")) abre(&espera[1], "concha"); }
    else if (!equipe_certa() || !monta_grupo()) return;
    if (!monta_partes() && (!espera[0].p || (!palco && !espera[1].p))) { larga_tudo(); return; }
    ativa = true; cabeca = true; vencida = false; fase = PARADA; espera_q = 0; troca = 0; numeros = 0;
    for (int i = 0; i < 10; i++) pv[i] = par(0x3bf4 + 2 * i);
  }
  conta_dano();
  if (partes) for (int i = 0; i < 4; i++) { /* sem numero na tela (veneno, golpe que derruba de vez) e na volta */
    if (ram[0x2eae + 32 * i] == 0xff || !par(0x3c1c + 2 * i)) continue;
    int d = lugar_de(i);
    bool falta = fase == CLIPE, fora = par(0x3bf4 + 2 * i) == 0;
    for (int j = 0; j < numeros; j++) falta |= numero[j].quem == i && numero[j].idade < 0;
    if (falta) continue;
    if (fora && !reage[d].cai) sente(d, true);
    else if (!fora && reage[d].cai && !reage[d].volta) reage[d].volta = 1;
  }
  if (palco) {
    for (int i = 0; i < inimigos; i++) {
      Inimigo* q = &inimigo[i];
      bool falta = fase == CLIPE;          /* o golpe que derruba ainda vai aparecer */
      for (int j = 0; j < numeros; j++) falta |= numero[j].quem == q->m + 4 && numero[j].idade < 0;
      if (q->caiu || falta || vivo(q->m)) continue;
      q->caiu = true;
      if (baniu) q->sumiu = true; else faz(q, DERROTA);
    }
  } else if (!vencida && fase == PARADA) {
    bool falta = false;                    /* o ultimo golpe ainda vai aparecer */
    for (int i = 0; i < numeros; i++) falta |= numero[i].idade < 0;
    if (par(0x3bfe) == 0) { if (!falta) { vencida = true; comeca("derrota", 0); } }
    else {
      bool fora = ram[0x2f2f] & 2;
      if (fora != cabeca && ram[0x2f2f] & 1 && ram[0x2f2f] != 0xff) { comeca(fora ? "sai" : "recolhe", 0); cabeca = fora; }
    }
  }
  luta3d_passa();
}

/* a cena ocupa a largura toda; embaixo dela ficam os cartoes */
static float zoom(void) { float k = tela_l / 1440; return k > 1 ? 1 : k; }
static float esquerda(void) {
  float k = zoom(), l = CENA_L * k, x = tela_l / 2 - 935 * k;
  return x > 0 ? 0 : x + l < tela_l ? tela_l - l : x;
}
void luta3d_lugar(int quem, float* x, float* y) {
  Inimigo* q = palco && quem >= 4 ? do_lugar(quem - 4) : NULL;
  if (q) { *x = esquerda() + q->x * zoom(); *y = (q->y - pecas[q->tipo].alto * q->e) * zoom(); return; }
  int i = lugar_de(quem);
  *x = esquerda() + onde[i][0] * zoom();
  *y = onde[i][1] * zoom();
}

static void desenha_partes(float k, float x, float e) {
  static const float perto[2] = { 0.75f, 0.28f }; /* quanto a luz do golpe pega em quem atira e nos outros */
  SDL_Renderer* r = tela_quem_desenha();
  const float* luz = golpe_partes && efeito.luz && efeito.f.quadro > 0 ? efeito.luz[efeito.f.quadro <= efeito.n ? efeito.f.quadro - 1 : efeito.n - 1] : NULL;
  float treme = acao_de == TERRA || acao_de == DO_WHELK ? 1 : 0.6f, dx = luz ? luz[3] * treme * k : 0, dy = luz ? luz[4] * treme * k : 0, pe = CENA_A * k, resto = 720 - pe;
  SDL_FRect d = { (x + dx) * e, dy * e, CENA_L * k * e, pe * e };
  if (dy > 0) { SDL_Rect o = { 0, 0, fundo_l, 16 }; SDL_FRect b = { d.x, 0, d.w, dy * e + 1 }; SDL_RenderCopyExF(r, fundo, &o, &b, 0, NULL, SDL_FLIP_VERTICAL); }
  SDL_RenderCopyF(r, fundo, NULL, &d);
  /* o chao continua por baixo dos cartoes: um espelho do fim do fundo */
  if (resto > 0 || dy < 0) {
    int alto = (int)((resto + 16) / k * fundo_a / CENA_A);
    SDL_Rect o = { 0, fundo_a - alto, fundo_l, alto };
    SDL_FRect b = { d.x, d.y + d.h, d.w, (resto + 16) * e };
    SDL_RenderCopyExF(r, fundo, &o, &b, 0, NULL, SDL_FLIP_VERTICAL);
  }
  desenha_inimigos(k, x + dx, e);
  bool ele = golpe_partes && acao_de == DO_WHELK, sumiu = vencida && fase == FIM;
  static const float branco[3] = { 1, 1, 1 };
  if (whelk[0].f.p && !ele && !sumiu) {
    const Parte* w = &whelk[!cabeca];
    float entra = whelk_dor.f.p ? whelk_dor_q / 3.0f : 0, sai = (whelk_dor.n * 2.5f - whelk_dor_q) / TROCA;
    if (entra > sai) entra = sai < 0 ? 0 : sai;
    if (entra < 1) desenha_parte(w, k, x + dx, dy, e, 1, whelk_claro ? branco : luz, whelk_claro ? whelk_claro * 0.055f : perto[0]);
    if (entra > 0) desenha_parte(&whelk_dor, k, x + dx, dy, e, entra, whelk_claro ? branco : luz, whelk_claro ? whelk_claro * 0.055f : perto[0]);
  }
  for (int i = 0; i < 3; i++) {
    float op = 0;
    if (golpe_partes && i == acao_de) { /* passa da espera para a acao e volta */
      float fim = (acao.n * 2.5f - passo) / TROCA;
      op = (float)passo / TROCA;
      if (op > 1) op = 1;
      if (op > fim) op = fim < 0 ? 0 : fim;
    }
    const Parte* base = &corpo[i];
    float entra = reage[i].p.f.p ? (float)reage[i].passo / 3 : 0; /* o tranco entra rapido e sai devagar */
    if (reage[i].volta > 0 && entra > reage[i].volta) entra = reage[i].volta;
    float vai_x = jeito[i].x * k;            /* quem fugiu corre para fora da tela */
    if (jeito[i].op >= 1) base = &jeito[i].p;
    if (op < 1 && entra >= 1) base = &reage[i].p;
    if (op < 1) desenha_parte(base, k, x + dx + vai_x, dy, e, 1, luz, perto[!golpe_partes || i != acao_de]);
    if (op < 1 && jeito[i].op > 0 && jeito[i].op < 1 && base != &reage[i].p) desenha_parte(&jeito[i].p, k, x + dx + vai_x, dy, e, jeito[i].op, luz, perto[1]);
    if (op < 1 && entra > 0 && entra < 1) desenha_parte(&reage[i].p, k, x + dx, dy, e, entra, luz, perto[1]);
    if (!ele) desenha_parte(&acao, k, x + dx, dy, e, op, luz, perto[0]);
  }
  if (ele && !sumiu) desenha_parte(&acao, k, x + dx, dy, e, 1, luz, perto[1]);
  if (golpe_partes) desenha_parte(&efeito, k, x + dx, dy, e, 1, NULL, 0);
}

void luta3d_desenha(void) {
  float k = zoom(), x = esquerda(), e = tela_l > 0 ? tela_por_unidade() : 1;
  SDL_FRect d = { x * e, 0, CENA_L * k * e, CENA_A * k * e };
  Filme* f = fase == PARADA || agindo >= 0 ? &espera[!cabeca] : &agora;
  Filme* s = saindo.t ? &saindo : &espera[!cabeca];
  float op = troca ? 1 - (float)troca / TROCA : 1;
  caixa(0, 0, tela_l, 720, 0xff060818u);
  if (partes && (fase == PARADA || agindo >= 0 || golpe_partes || (vencida && fase == FIM))) desenha_partes(k, x, e);
  else {
  if (troca) mostra(s, d, 1);
  mostra(f, d, op);
  if (palco) { desenha_inimigos(k, x, e); if (brilho.t) mostra(&brilho, d, 1); }
  /* o chao continua por baixo dos cartoes: um espelho do fim da cena, escurecendo */
  float pe = CENA_A * k, resto = 720 - pe;
  if (resto > 1 && f->t) {
    int alto = (int)(resto / k);
    SDL_Rect o = { 0, f->a - alto, f->l, alto };
    SDL_FRect b = { d.x, d.h, d.w, resto * e };
    SDL_SetTextureAlphaMod(f->t, 255);
    SDL_RenderCopyExF(tela_quem_desenha(), f->t, &o, &b, 0, NULL, SDL_FLIP_VERTICAL);
  }
  }
  degrade(0, 560, tela_l, 160, 0x00060818u, 0xc0060818u, false);
  if (nucleo_brilho < 15) caixa(0, 0, tela_l, 720, alfa(0xff000000u, 1 - nucleo_brilho / 15.0f));
}

void luta3d_numeros(void) {
  for (int i = 0; i < numeros; i++) if (numero[i].idade >= 0) {
    char s[16];
    float x, y, t = numero[i].idade, op = t > 52 ? (64 - t) / 12 : 1;
    int n = snprintf(s, sizeof s, "%d", numero[i].valor);
    luta3d_lugar(numero[i].quem, &x, &y);
    y += 30;
    for (int j = 0; j < n; j++) {
      char c[2] = { s[j], 0 };
      float q = t - 3.5f * j, cx = x + (j - (n - 1) / 2.0f) * 30;
      if (q < 0) continue;
      float cy = y - 46 * fabsf(sinf((q > 27 ? 1 : q / 27) * 3.14159f)) - 28;
      Cor borda = alfa(numero[i].cura ? 0xff14281au : 0xff1c1028u, op);
      for (int a = 0; a < 8; a++) escreve(FORTE, 50, cx + 3 * cosf(a * 0.7854f), cy + 3 * sinf(a * 0.7854f), CENTRO, borda, c);
      escreve(FORTE, 50, cx, cy, CENTRO, alfa(numero[i].cura ? 0xffb0ffa0u : 0xffffffffu, op), c);
    }
  }
}

/* ---- a abertura ---- */

static Filme filme;
static enum { NENHUMA, PASSA, SAI } cena;
static int cena_q, sem_neve;
static bool ja_foi;                        /* uma vez por partida */
static bool na_neve;

bool abertura_na_tela(void) { return cena != NENHUMA; }
void abertura_esquece(void) {
  if (cena != NENHUMA) { sons_filme(NULL); linha_espera(0); }
  fecha(&filme); cena = NENHUMA; ja_foi = na_neve = false;
}

void abertura_depois(Console* jogo, int brilho) {
  na_neve = jogo->video.modo == 7 && brilho > 0;
  /* o relogio da partida: so a abertura tem esta cena nos primeiros minutos */
  if (cena != NENHUMA || ja_foi || !tem_abertura || !modo_magitek || !na_neve || ram[0x021b] || ram[0x021c] > 9) return;
  if (!abre(&filme, "abertura")) { ja_foi = true; return; }
  char c[1100];
  snprintf(c, sizeof c, "%s/abertura.ogg", pasta);
  sons_filme(c);
  linha_espera(2);
  cena = PASSA; cena_q = 0; ja_foi = true;
}

bool abertura_quadro(uint32_t* b) {
  static uint32_t antes;
  uint32_t novo = *b & ~antes;
  antes = *b;
  if (cena == NENHUMA) return false;
  if (cena == PASSA) {
    vai(&filme, QUADRO24(++cena_q));
    if (!filme.acabou && !(cena_q > 60 && novo & (B_A | B_START))) return true;
    sons_filme(NULL);
    cena = SAI; cena_q = sem_neve = 0;
  }
  /* no jogo, um botao pula a marcha; o filme ja a mostrou */
  *b = cena_q++ % 16 < 6 && na_neve ? B_A : 0;
  sem_neve = na_neve ? 0 : sem_neve + 1;
  if (sem_neve > 20 || cena_q > 1200) { fecha(&filme); cena = NENHUMA; linha_espera(0); }
  return false;
}

void abertura_desenha(void) {
  float e = tela_por_unidade(), l = 1280, a = 720;
  caixa(0, 0, tela_l, 720, 0xff000000u);
  if (cena != PASSA) return;
  if (tela_l < l) { a = 720 * tela_l / l; l = tela_l; }
  mostra(&filme, (SDL_FRect){ (tela_l - l) / 2 * e, (720 - a) / 2 * e, l * e, a * e }, 1);
}
