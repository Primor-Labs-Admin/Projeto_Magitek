#include "luta3d.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "arquivos.h"
#include "batalha.h"
#include "dados.h"
#include "linha.h"
#include "nucleo.h"
#include "png.h"
#include "sons.h"
#include "tela.h"
#include "vp9.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#define PL_MPEG_IMPLEMENTATION
#include "externo/pl_mpeg.h"
#pragma GCC diagnostic pop

bool modo_magitek = true;
static char pasta[1000];
static bool tem_luta;

static int par(int a) { return ram[a] | ram[a + 1] << 8; }
static bool existe(const char* nome) {
  char c[1100];
  snprintf(c, sizeof c, "%s/%s", pasta, nome);
  return arq_tem(c);
}
void luta3d_prepara(const char* p) {
  snprintf(pasta, sizeof pasta, "%s", p);
  tem_luta = (existe("espera.mpg") && existe("concha.mpg")) || existe("partes/whelk-espera.mpg") || existe("partes/whelk-espera.ivf");
}
bool luta3d_tem(void) { return tem_luta; }

/* ---- filme: 24 quadros por segundo, sempre para a frente ---- */

/* NOME.mpg, se houver; senao NOME.ivf, o mesmo filme em VP9, bem menor (jogo/ferramentas/junta_dados.py) */
typedef struct { void* p; plm_t* m; Vp9* v; size_t n, o; SDL_Texture* t; int l, a, quadro; bool acabou, cinza; } Filme; /* p: o arquivo na memoria */

static void fecha(Filme* f) { if (f->m) plm_destroy(f->m); else free(f->p); vp9_solta(f->v); if (f->t) SDL_DestroyTexture(f->t); memset(f, 0, sizeof *f); }

static bool poe_quadro(Filme* f) {
  Vp9Quadro q = { 0 };
  int larga, alta; /* a textura */
  if (f->v) {
    const uint8_t* d;
    size_t t;
    if (!ivf_pacote(f->p, f->n, &f->o, &d, &t) || !vp9_le(f->v, d, t, &q) || q.cheio) { f->acabou = true; return false; }
    larga = (q.l + 1) & ~1; alta = (q.a + 1) & ~1;
  } else {
    plm_frame_t* m = plm_decode_video(f->m);
    if (!m) { f->acabou = true; return false; }
    q = (Vp9Quadro){ (int)m->width, (int)m->height, { (int)m->y.width, (int)m->cb.width, (int)m->cr.width }, { m->y.data, m->cb.data, m->cr.data }, false };
    larga = (int)m->y.width; alta = (int)m->y.height;
  }
  if (!f->t) {
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    f->l = q.l; f->a = q.a;
    f->t = SDL_CreateTexture(tela_quem_desenha(), SDL_PIXELFORMAT_IYUV, SDL_TEXTUREACCESS_STREAMING, larga, alta);
    if (!f->t) { f->acabou = true; return false; }
    SDL_SetTextureBlendMode(f->t, SDL_BLENDMODE_BLEND);
  }
  static uint8_t neutro[1024 * 540];       /* cinza (pedra): a mesma imagem, sem as cores */
  if (f->cinza && q.l <= 2048 && q.a <= 1080) {
    memset(neutro, 128, sizeof neutro);
    SDL_UpdateYUVTexture(f->t, NULL, q.p[0], q.passo[0], neutro, 1024, neutro, 1024);
  } else
  SDL_UpdateYUVTexture(f->t, NULL, q.p[0], q.passo[0], q.p[1], q.passo[1], q.p[2], q.passo[2]);
  f->quadro++;
  return true;
}

static bool abre(Filme* f, const char* nome) {
  char c[1100];
  memset(f, 0, sizeof *f);
  snprintf(c, sizeof c, "%s/%s.mpg", pasta, nome);
  if ((f->p = arq_le(c, &f->n))) {
    if (!(f->m = plm_create_with_memory(f->p, f->n, 1))) { fecha(f); return false; }
    plm_set_audio_enabled(f->m, 0);
  } else {
    snprintf(c, sizeof c, "%s/%s.ivf", pasta, nome);
    if (!(f->p = arq_le(c, &f->n))) return false;
    if (!(f->v = vp9_cria(f->n > 2000000 ? 4 : 2))) { fecha(f); return false; }
  }
  SDL_SetYUVConversionMode(SDL_YUV_CONVERSION_BT601);
  if (poe_quadro(f)) return true;
  fecha(f);
  return false;
}

/* o quadro n (a partir de 0) na textura; os do meio so passam pelo leitor */
static void vai(Filme* f, int n) { while (f->p && !f->acabou && f->quadro <= n) poe_quadro(f); }
static void do_comeco(Filme* f) { if (f->m) plm_rewind(f->m); f->o = 0; f->quadro = 0; f->acabou = false; poe_quadro(f); }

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
typedef struct { uint8_t* d; size_t n; bool vp9; int alto, de[ACOES], quantos[ACOES], quadros; const uint8_t* tabela; } Pecas;
static const struct { int id; const char* nome; bool mina; int bate[2]; } tipos[] = { { 0x000, "guarda", false, { 16, 28 } }, { 0x019, "lobo", false, { 16, 25 } }, { 0x01b, "mamute", false, { 19, 33 } },
  { 0x013, "rato", true, { 16, 28 } }, { 0x04d, "cobrador", true, { 16, 28 } }, { 0x046, "vaporita", true, { 16, 29 } } };
#define TIPOS (int)SDL_arraysize(tipos)
static Pecas pecas[TIPOS];
typedef struct { int m, tipo, acao, passo, quadro, claro, l, a; bool caiu, sumiu, cinza, medido; float x, y, e, op, anda, meio[2], vai[2]; SDL_Texture* t; Vp9* v; } Inimigo; /* meio: o centro do corpo parado; vai: quanto ele ja saiu dali */
static Inimigo inimigo[6];
static int inimigos, agindo = -1;          /* agindo: o inimigo que ataca agora */
static char palco;                         /* 0: a luta do Whelk; v: vila; m: mina */
static bool baniu;                         /* o ultimo golpe foi o Banimento: quem sai nao cai, some */
static Filme brilho;                       /* so a luz do golpe, somada por cima dos inimigos */

static int32_t int_de(const uint8_t* p) { int32_t v; memcpy(&v, p, 4); return v; }
static void larga_pecas(void) {
  for (int i = 0; i < inimigos; i++) { if (inimigo[i].t) SDL_DestroyTexture(inimigo[i].t); vp9_solta(inimigo[i].v); }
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
  size_t tam;
  uint8_t* d = arq_le(c, &tam);
  if (!d) return false;
  long n = (long)tam;
  bool bom = n > 16 && (!memcmp(d, "CAM1", 4) || !memcmp(d, "CAM2", 4));
  p->vp9 = bom && d[3] == '2'; /* CAM2: os quadros de cada acao sao um filme VP9, com cor e recorte lado a lado */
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
    if (q->t && pecas[q->tipo].vp9 && !(q->v = vp9_cria(1))) { SDL_DestroyTexture(q->t); q->t = NULL; }
    if (!q->t) { larga_pecas(); fecha(&espera[0]); return false; }
  }
  palco = mina ? 'm' : 'v';
  return true;
}

static float ritmo(int d);                 /* os efeitos de status, mais abaixo. d: 0 a 2 equipe, 3 em diante os inimigos */
static void poe_tom(int d);
static float tom[3] = { 1, 1, 1 };         /* a cor de quem esta sendo desenhado agora */
static void veste(int i, float* ve, float* dupla, float* sobe);
static void desenha_status_i(int i, bool frente, float k, float x0, float e);

static void passa_inimigos(void) {
  for (int i = 0; i < inimigos; i++) {
    Inimigo* q = &inimigo[i];
    int k = pecas[q->tipo].quantos[q->acao];
    if (q->acao == ESPERA_I) { q->anda += ritmo(3 + i); int n = (int)q->anda; q->anda -= (float)n; q->passo += n; } /* so a respiracao muda de passo */
    else q->passo++;
    if (q->claro) q->claro--;
    if (q->sumiu) { q->op -= 0.03f; if (q->op < 0) q->op = 0; continue; }
    if (q->passo * 2 / 5 < k) continue;
    if (q->acao == DERROTA) { q->op -= 0.03f; if (q->op < 0) q->op = 0; }
    else if (q->acao == ESPERA_I) q->passo = 0;
    else faz(q, ESPERA_I);
  }
}

/* o quadro n da peca: continua de onde o filme da acao estava, ou recomeca do quadro inteiro que abre cada acao. Cor cheia, ja multiplicada pelo recorte */
static uint32_t* quadro_vp9(Inimigo* q, const Pecas* p, int n) {
  int ini = p->de[q->acao], de = q->quadro >= ini && q->quadro < n ? q->quadro + 1 : ini;
  Vp9Quadro m = { 0 };
  for (; de <= n; de++) { const uint8_t* f = p->tabela + de * 24; if (!vp9_le(q->v, p->d + int_de(f + 16), (size_t)int_de(f + 20), &m)) return NULL; }
  const uint8_t* f = p->tabela + n * 24;
  q->l = int_de(f + 8); q->a = int_de(f + 12);
  if (!m.cheio || q->l < 1 || q->a < 1 || m.l < 2 * q->l || m.a < q->a) return NULL;
  uint32_t* px = malloc((size_t)q->l * (size_t)q->a * 4);
  if (!px) return NULL;
  for (int y = 0; y < q->a; y++) {
    const uint8_t *Y = m.p[0] + y * m.passo[0], *U = m.p[1] + y * m.passo[1], *V = m.p[2] + y * m.passo[2], *R = Y + m.l / 2;
    uint32_t* o = px + y * q->l;
    for (int x = 0; x < q->l; x++) {
      int a = R[x] < 5 ? 0 : R[x] > 250 ? 255 : R[x], u = U[x] - 128, v = V[x] - 128, c = Y[x] * 65536 + 32768;
      int r = (c + 91881 * v) >> 16, g = (c - 22554 * u - 46802 * v) >> 16, b = (c + 116130 * u) >> 16;
      o[x] = (uint32_t)a << 24 | (uint32_t)SDL_clamp(r, 0, a) << 16 | (uint32_t)SDL_clamp(g, 0, a) << 8 | (uint32_t)SDL_clamp(b, 0, a);
    }
  }
  return px;
}

/* onde o corpo esta neste quadro (a sombra, mais clara, nao conta): os efeitos acompanham quem salta */
static void mede_corpo(Inimigo* q, const uint8_t* f, const uint32_t* px) {
  double x = 0, y = 0;
  int n = 0;
  for (int j = 0; j < q->a; j += 4) for (int i = 0; i < q->l; i += 4) if (px[j * q->l + i] >> 24 > 220) { x += i; y += j; n++; }
  if (!n) return;
  float c[2] = { int_de(f) + (float)(x / n), int_de(f + 4) + (float)(y / n) };
  if (!q->medido && q->acao == ESPERA_I) { memcpy(q->meio, c, sizeof c); q->medido = true; }
  for (int i = 0; i < 2 && q->medido; i++) q->vai[i] = c[i] - q->meio[i];
}
static void sem_cor(uint32_t* px, int n) { for (int i = 0; i < n; i++) { uint32_t p = px[i], c = ((p >> 16 & 255) * 77 + (p >> 8 & 255) * 150 + (p & 255) * 29) >> 8; px[i] = (p & 0xff000000u) | c * 0x10101u; } }

static void desenha_inimigos(float k, float x0, float e) {
  for (int i = 0; i < inimigos; i++) {
    Inimigo* q = &inimigo[i];
    const Pecas* p = &pecas[q->tipo];
    int n = q->passo * 2 / 5, d = p->quantos[q->acao];
    if (q->op <= 0) continue;
    n = p->de[q->acao] + (n < d ? n : d - 1);
    const uint8_t* f = p->tabela + n * 24;
    if (n != q->quadro) {
      const uint8_t* im = p->d + int_de(f + 16);
      uint32_t* px = p->vp9 ? quadro_vp9(q, p, n) : (im[0] == 0xff ? jpg_recorte : png_le)(im, (size_t)int_de(f + 20), &q->l, &q->a); /* ff: JPEG, cor e recorte lado a lado */
      if (px && q->l <= 800 && q->a <= 480) { mede_corpo(q, f, px); if (q->cinza) sem_cor(px, q->l * q->a); SDL_Rect r = { 0, 0, q->l, q->a }; SDL_UpdateTexture(q->t, &r, px, q->l * 4); q->quadro = n; }
      free(px);
    }
    if (q->quadro < 0) continue;
    f = p->tabela + q->quadro * 24;
    SDL_Rect o = { 0, 0, q->l, q->a };
    SDL_FRect b = { (x0 + (q->x + int_de(f) * q->e) * k) * e, (q->y + int_de(f + 4) * q->e) * k * e, q->l * q->e * k * e, q->a * q->e * k * e };
    float ve, dupla, sobe;
    veste(i, &ve, &dupla, &sobe);
    b.y -= sobe * k * e;
    desenha_status_i(i, false, k, x0, e);
    poe_tom(3 + i);
    SDL_SetTextureColorMod(q->t, (uint8_t)(255 * tom[0]), (uint8_t)(255 * tom[1]), (uint8_t)(255 * tom[2]));
    SDL_SetTextureBlendMode(q->t, SDL_BLENDMODE_BLEND);
    if (dupla > 0) for (int j = -1; j < 2; j += 2) {
      SDL_FRect c = b;
      c.x += j * (34 + 8 * sinf(espera_q * 0.07f)) * q->e * k * e;
      SDL_SetTextureAlphaMod(q->t, (uint8_t)(255 * q->op * dupla));
      SDL_RenderCopyF(tela_quem_desenha(), q->t, &o, &c);
    }
    SDL_SetTextureAlphaMod(q->t, (uint8_t)(255 * q->op * ve));
    SDL_RenderCopyF(tela_quem_desenha(), q->t, &o, &b);
    poe_tom(-1);
    SDL_SetTextureColorMod(q->t, 255, 255, 255);
    if (q->claro) { /* o golpe acertou: um clarao que passa */
      SDL_SetTextureBlendMode(q->t, SDL_BLENDMODE_ADD);
      SDL_SetTextureAlphaMod(q->t, (uint8_t)(q->claro * 14));
      SDL_RenderCopyF(tela_quem_desenha(), q->t, &o, &b);
    }
    desenha_status_i(i, true, k, x0, e);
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

/* por_s: quadros por segundo. boca e alvo: de onde o golpe sai e onde ele acerta no filme; mira: como levar a ponta do alvo ate quem foi escolhido
   (0 nada; 1 raio reto, da boca ao alvo; 2 o que cai no alvo vai inteiro; 3 tudo junto, a partir do quadro desde) */
typedef struct { Filme f; float x, y; int l, a, n, por_s; float (*luz)[5]; float boca[2], alvo[2]; int mira, desde; } Parte;
#define QUADRO(p, q) ((q) * (p).por_s / 60)
#define DURA(p) ((p).n * 60.0f / (p).por_s)
static Parte corpo[3], acao, efeito;
static Parte whelk[2], whelk_dor;          /* parado: com a cabeca de fora e com ela na concha; e o golpe recebido */
static int whelk_claro, whelk_dor_q;
enum { DO_WHELK = 3 };                     /* acao_de, quando quem age e ele */
static int acao_de;                        /* de quem e a acao */
static struct { Parte p; int passo; bool cai; float volta; } reage[3]; /* golpe recebido, ou inconsciente: fica no ultimo quadro ate alguem o reanimar */
static struct { Parte p; int passo; bool foge; float op, x; } jeito[3]; /* defender ou fugir, enquanto durar */
static int relogio[3];                     /* a respiracao de cada um, em quadros do jogo; os golpes comecam e acabam no compasso dela */
static float leva[6][2];
static int levas;                          /* os alvos; quanto a ponta do golpe de agora anda para acertar quem foi escolhido */
static bool partes, golpe_partes;          /* a luta e por partes; o golpe de agora tambem */
static SDL_Texture* fundo;
static int fundo_l, fundo_a;

static int lugar_de(int quem);
static void larga_parte(Parte* p) { fecha(&p->f); free(p->luz); memset(p, 0, sizeof *p); }
static bool le_parte(Parte* p, const char* nome) {
  char c[1100];
  memset(p, 0, sizeof *p);
  snprintf(c, sizeof c, "%s/partes/%s.txt", pasta, nome);
  size_t tam;
  char* t = (char*)arq_le(c, &tam);
  if (!t) return false;
  int k = 0, j = 0;
  bool bom = sscanf(t, "%f %f %d %d %d%n", &p->x, &p->y, &p->l, &p->a, &p->n, &k) == 5 && p->n > 0 && p->n < 4096;
  p->por_s = 24;
  if (bom && sscanf(t + k, " mira %d %f %f %f %f %d %d%n", &p->por_s, p->boca, p->boca + 1, p->alvo, p->alvo + 1, &p->mira, &p->desde, &j) == 7) { bom = p->por_s > 0 && p->por_s <= 60; k += j; }
  if (bom && (p->luz = calloc((size_t)p->n, sizeof *p->luz))) {
    char *de = t + k, *ate = de;
    for (int i = 0; i < p->n * 5; i++, de = ate) { p->luz[i / 5][i % 5] = strtof(de, &ate); if (ate == de) { free(p->luz); p->luz = NULL; break; } }
  }
  free(t);
  snprintf(c, sizeof c, "partes/%s", nome);
  bom = bom && abre(&p->f, c) && p->f.l >= 2 * p->l && p->f.a >= p->a;
  if (!bom) larga_parte(p);
  return bom;
}
static void larga_status(void);
static void larga_partes(void) {
  for (int i = 0; i < 3; i++) { larga_parte(&corpo[i]); larga_parte(&reage[i].p); larga_parte(&jeito[i].p); }
  memset(jeito, 0, sizeof jeito);
  memset(reage, 0, sizeof reage);
  larga_status();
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
  uint32_t* px = NULL;
  for (int j = 0; j < 2 && !px; j++) { /* o .png, se houver; senao o .mgt */
    size_t n;
    snprintf(c, sizeof c, "%s/partes/fundo-%c.%s", pasta, palco ? palco : 'm', j ? "mgt" : "png");
    uint8_t* d = arq_le(c, &n);
    if (d) px = (j ? mgt_le : png_le)(d, n, &fundo_l, &fundo_a);
    free(d);
  }
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
  if (px && (fundo = SDL_CreateTexture(tela_quem_desenha(), SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, fundo_l, fundo_a))) { SDL_UpdateTexture(fundo, NULL, px, fundo_l * 4); SDL_SetTextureBlendMode(fundo, SDL_BLENDMODE_NONE); }
  free(px);
  if (!fundo) { larga_partes(); return false; }
  return partes = true;
}
/* o quadro n de um laco */
static void gira_parte(Parte* p, int n) { n %= p->n; if (n < p->f.quadro - 1) do_comeco(&p->f); vai(&p->f, n); }

/* ---- os efeitos de status (status.py, status_filmes.py): uma volta que se repete em redor da armadura, metade por tras e metade na frente.
   A armadura e de metal e nao muda de forma: muda so a cor, o passo da respiracao e o lugar ---- */

enum { ST_PARADO = 0, ST_LENTO, ST_RAPIDO, ST_PEDRA, ST_SONO, ST_INVISIVEL, ST_IMAGEM, ST_FLUTUA, ST_FURIA, ST_CEGO = 12, ST_MUDO, ST_CONFUSO };
static const struct { int fonte, bit; const char* nome; float tom[3]; } sinal[] = { /* fonte: 0 e 1 em $3EE4, 2 e 3 em $3EF8. tom: a cor que a armadura pega */
  { 2, 0x10, "parado", { .74f, .68f, .76f } }, { 2, 0x04, "lento", { .80f, .78f, 1 } }, { 2, 0x08, "rapido", { 1, .96f, .82f } }, { 0, 0x40, "pedra", { .84f, .86f, .92f } },
  { 1, 0x80, "sono", { .72f, .78f, .96f } }, { 0, 0x10, NULL, { 1, 1, 1 } }, { 1, 0x04, NULL, { 1, 1, 1 } }, { 3, 0x80, "flutua", { 1, 1, 1 } }, { 1, 0x10, "furia", { 1, .74f, .64f } },
  { 0, 0x04, "veneno", { .88f, 1, .80f } }, { 0, 0x02, "zumbi", { .78f, .90f, .72f } }, { 1, 0x40, "sangria", { 1, .84f, .82f } }, { 0, 0x01, "cego", { 1, 1, 1 } },
  { 1, 0x08, "mudo", { 1, 1, 1 } }, { 1, 0x20, "confuso", { 1, 1, 1 } }, { 2, 0x02, "regenera", { 1, 1, 1 } }, { 3, 0x04, "volta", { 1, 1, 1 } },
  { 2, 0x40, "protegido", { 1, 1, 1 } }, { 2, 0x20, "casco", { 1, 1, 1 } }, { 2, 0x80, "reflexo", { 1, 1, 1 } } };
enum { SINAIS = (int)SDL_arraysize(sinal), ESPERA_SINAL = 90 };
static Parte st[SINAIS];
static int st_passo[SINAIS];
static struct { bool tem; int falta; float op; } st_de[9][SINAIS]; /* falta: ha quantos quadros a memoria ja mudou e a tela ainda nao */
static float st_anda[3];
static bool st_novo;                       /* a luta acabou de comecar: o que ja havia aparece logo */
static void larga_status(void) {
  for (int s = 0; s < SINAIS; s++) larga_parte(&st[s]);
  memset(st_de, 0, sizeof st_de); memset(st_anda, 0, sizeof st_anda);
  st_novo = true;
}
static void ve_status(int d, int i, bool fora) { /* i: o lugar na memoria, 0 a 3 equipe, 4 a 9 monstros */
  int f[4] = { ram[0x3ee4 + 2 * i], ram[0x3ee5 + 2 * i], ram[0x3ef8 + 2 * i], ram[0x3ef9 + 2 * i] };
  for (int s = 0; s < SINAIS; s++) {
    bool quer = !fora && f[sinal[s].fonte] & sinal[s].bit && !(i >= 4 && s == ST_FLUTUA); /* flutuar e o normal de muitos monstros */
    if (quer == st_de[d][s].tem) st_de[d][s].falta = 0;
    /* o jogo muda a memoria antes de mostrar o golpe: espera ele acertar, como os numeros */
    else if (fora || st_novo || (fase == CLIPE ? st_de[d][s].falta++, QUADRO24(passo) >= bate : ++st_de[d][s].falta > ESPERA_SINAL)) st_de[d][s].tem = quer;
    float* op = &st_de[d][s].op;
    *op += st_de[d][s].tem ? 1 / 18.0f : -1 / 18.0f;
    *op = SDL_clamp(*op, 0, 1);
  }
}
static void passa_status(void) {
  for (int i = 0; i < 4; i++) {
    if (ram[0x2eae + 32 * i] == 0xff || !par(0x3c1c + 2 * i)) continue;
    ve_status(lugar_de(i), i, ram[0x3ee4 + 2 * i] & 0x80 || !par(0x3bf4 + 2 * i) || ram[0x3a39] >> i & 1); /* inconsciente ou ja fugiu */
  }
  for (int i = 0; i < inimigos; i++) { /* quem ja perdeu na memoria, mas ainda nao na tela, fica como esta ate cair */
    Inimigo* q = &inimigo[i];
    if (q->caiu || vivo(q->m)) ve_status(3 + i, 4 + q->m, q->caiu);
    bool cinza = st_de[3 + i][ST_PEDRA].op > 0.5f;
    if (cinza != q->cinza) { q->cinza = cinza; q->quadro = -1; }
  }
  st_novo = false;
  for (int s = 0; s < SINAIS; s++) {
    bool usa = false;
    for (int d = 0; d < 3 + inimigos; d++) usa |= st_de[d][s].op > 0;
    if (!usa || !sinal[s].nome) { if (st[s].f.p) larga_parte(&st[s]); st_passo[s] = 0; continue; }
    if (!st[s].f.p) {
      char c[40];
      if (st_passo[s] < 0) continue;       /* o filme nao existe: fica so o sinal sobre a cabeca */
      snprintf(c, sizeof c, "st-%s", sinal[s].nome);
      if (!le_parte(&st[s], c) || st[s].f.a < 2 * st[s].a) { larga_parte(&st[s]); st_passo[s] = -1; continue; }
    }
    gira_parte(&st[s], QUADRO(st[s], ++st_passo[s]));
  }
  for (int d = 0; d < 3; d++) {
    bool cinza = st_de[d][ST_PEDRA].op > 0.5f;
    if (cinza != corpo[d].f.cinza) { corpo[d].f.cinza = cinza; do_comeco(&corpo[d].f); }
  }
}
/* quantos quadros a respiracao anda agora: parada, devagar ou depressa */
static float ritmo(int d) { return st_de[d][ST_PARADO].tem || st_de[d][ST_PEDRA].tem ? 0 : st_de[d][ST_LENTO].tem || st_de[d][ST_SONO].tem ? 0.4f : st_de[d][ST_RAPIDO].tem ? 1.7f : 1; }
static int ritmo_de(int d) {
  st_anda[d] += ritmo(d);
  int n = (int)st_anda[d];
  st_anda[d] -= (float)n;
  return n;
}
static void poe_tom(int d) {
  for (int c = 0; c < 3; c++) tom[c] = 1;
  for (int s = 0; d >= 0 && s < SINAIS; s++) {
    float f = st_de[d][s].op * (s == ST_FURIA ? 0.75f + 0.25f * sinf(espera_q * 0.16f) : 1);
    for (int c = 0; c < 3; c++) tom[c] *= 1 - f * (1 - sinal[s].tom[c]);
  }
}
/* frente: a metade de baixo do filme. o: o retangulo na tela; vira: espelhado */
static void poe_sinal(Parte* p, float op, bool frente, SDL_FRect o, bool vira) {
  SDL_Renderer* r = tela_quem_desenha();
  uint8_t b = (uint8_t)(255 * op);
  SDL_Rect cor = { 0, frente ? p->a : 0, p->l, p->a }, recorte = cor;
  SDL_RendererFlip v = vira ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
  recorte.x = p->l;
  SDL_SetTextureAlphaMod(p->f.t, 255); SDL_SetTextureColorMod(p->f.t, b, b, b);
  SDL_SetTextureBlendMode(p->f.t, SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE_MINUS_SRC_COLOR, SDL_BLENDOPERATION_ADD, SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD));
  SDL_RenderCopyExF(r, p->f.t, &recorte, &o, 0, NULL, v);
  SDL_SetTextureBlendMode(p->f.t, SDL_BLENDMODE_ADD);
  SDL_RenderCopyExF(r, p->f.t, &cor, &o, 0, NULL, v);
}
/* na equipe: o chao entre os pes de cada um; as medidas do filme sao as da armadura da Terra */
static void desenha_status(int d, bool frente, float k, float x0, float y0, float e) {
  static const float pe[3][3] = { { 1138, 519, 1 }, { 1390, 570, .76f }, { 1558, 645, .80f } };
  for (int s = 0; s < SINAIS; s++) {
    Parte* p = &st[s];
    if (!p->f.t || st_de[d][s].op <= 0) continue;
    SDL_FRect o = { (x0 + (pe[d][0] + (p->x - pe[0][0]) * pe[d][2]) * k) * e, (y0 + (pe[d][1] + (p->y - pe[0][1]) * pe[d][2]) * k) * e, p->l * pe[d][2] * k * e, p->a * pe[d][2] * k * e };
    if (s == ST_CEGO && d != TERRA) o.y += 30 * k * e; /* a cabeca dos soldados fica mais baixa na armadura */
    poe_sinal(p, st_de[d][s].op, frente, o, false);
  }
}
/* nos inimigos, que olham para o outro lado: os do corpo tomam a largura e a altura de cada um; os da cabeca (sono, mudo, confuso, cego) vao ate ela.
   Medidas na peca parada, a partir do pe: meio do corpo, chao (quem voa: a sombra), largura e altura do efeito, alto da cabeca, rosto, tamanho do sinal da cabeca */
static void desenha_status_i(int i, bool frente, float k, float x0, float e) {
  static const struct { float x, y, l, a, alto[2], rosto[2], t; } corpo_i[TIPOS] = { { -5, 0, .62f, .72f, { 5, -205 }, { 12, -160 }, .62f }, { -12, 0, .84f, .62f, { 68, -106 }, { 76, -72 }, .56f }, { -8, 8, 1.12f, .84f, { 84, -158 }, { 82, -108 }, .74f },
    { -3, 0, .58f, .55f, { 24, -142 }, { 22, -66 }, .52f }, { -3, 0, .54f, .56f, { 16, -144 }, { 22, -102 }, .52f }, { 4, -46, .58f, .62f, { 2, -218 }, { 4, -152 }, .62f } };
  const Inimigo* q = &inimigo[i];
  for (int s = 0; s < SINAIS; s++) {
    Parte* p = &st[s];
    if (!p->f.t || st_de[3 + i][s].op <= 0) continue;
    float l = corpo_i[q->tipo].l, a = corpo_i[q->tipo].a, px = corpo_i[q->tipo].x + q->vai[0], py = corpo_i[q->tipo].y, fx = 248, fy = 443; /* f: o ponto do filme que cai em p */
    if (s == ST_SONO || s == ST_MUDO || s == ST_CONFUSO || s == ST_CEGO) {
      const float* c = s == ST_MUDO || s == ST_CEGO ? corpo_i[q->tipo].rosto : corpo_i[q->tipo].alto;
      l = a = corpo_i[q->tipo].t; px = c[0] + q->vai[0]; py = c[1] + q->vai[1];
      if (s == ST_SONO) { fx = 215; fy = 140; } else if (s == ST_MUDO) { fx = 212; fy = 208; } else if (s == ST_CONFUSO) fy = 135; else fy = 180;
    }
    bool vira = s != ST_SONO;              /* as letras nao se espelham */
    if (vira) fx = p->l - fx;
    SDL_FRect o = { (x0 + (q->x + (px - fx * l) * q->e) * k) * e, (q->y + (py - fy * a) * q->e) * k * e, p->l * l * q->e * k * e, p->a * a * q->e * k * e };
    poe_sinal(p, st_de[3 + i][s].op * q->op, frente, o, vira);
  }
}
/* invisivel, imagem e flutuar: quanto se ve, quanto se ve das copias e quanto sobe */
static void veste(int i, float* ve, float* dupla, float* sobe) {
  *ve = 1 - 0.68f * st_de[3 + i][ST_INVISIVEL].op;
  *dupla = st_de[3 + i][ST_IMAGEM].op * 0.34f * *ve;
  *sobe = st_de[3 + i][ST_FLUTUA].op * 15;
}

static void sente(int i, bool cai) {
  char c[40];
  if (!partes || reage[i].cai) return;
  larga_parte(&reage[i].p);
  snprintf(c, sizeof c, "%s-%s", nome_lugar[i], cai ? "cai" : "dor");
  if (le_parte(&reage[i].p, c)) { reage[i].passo = 0; reage[i].cai = cai; reage[i].volta = 0; }
}
static void passa_reacoes(void) {
  for (int i = 0; i < 3; i++) if (reage[i].p.f.p) {
    int n = QUADRO(reage[i].p, ++reage[i].passo);
    if (reage[i].passo == 3 && !reage[i].cai) relogio[i] = 3;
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
    int n = QUADRO(jeito[d].p, ++jeito[d].passo);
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
  bool noite = palco == 'v' && forca > 0;  /* a noite da vila */
  SDL_SetTextureColorMod(p->f.t, byte_de((noite ? 0.84f : 1) * tom[0] * op), byte_de((noite ? 0.90f : 1) * tom[1] * op), byte_de(tom[2] * op));
  SDL_RenderCopyF(r, p->f.t, &cor, &d);
  if (luz && forca > 0 && luz[0] + luz[1] + luz[2] > 0.02f) { /* a luz do golpe em quem esta perto */
    SDL_SetTextureColorMod(p->f.t, byte_de(luz[0] * forca * op), byte_de(luz[1] * forca * op), byte_de(luz[2] * forca * op));
    SDL_RenderCopyF(r, p->f.t, &cor, &d);
  }
}

/* o efeito, com a ponta do alvo levada ate quem foi escolhido: uma malha que anda so do lado de la. A boca da arma nao sai do lugar */
enum { MALHA_L = 32, MALHA_A = 8 };
static void desenha_efeito(float k, float x0, float y0, float e, const float* leva, bool so_alvo) {
  const Parte* p = &efeito;
  float ex = p->alvo[0] - p->boca[0], ey = p->alvo[1] - p->boca[1], q = ex * ex + ey * ey;
  if (!p->f.t) return;
  if (!p->mira || (fabsf(leva[0]) < 1 && fabsf(leva[1]) < 1) || q < 1 || p->f.quadro - 1 < p->desde) { desenha_parte(p, k, x0, y0, e, 1, NULL, 0); return; }
  static SDL_Vertex v[2][(MALHA_L + 1) * (MALHA_A + 1)];
  static int ordem[MALHA_L * MALHA_A * 6];
  int tl, ta, n = 0, m = 0;
  SDL_QueryTexture(p->f.t, NULL, NULL, &tl, &ta);
  for (int j = 0; j <= MALHA_A; j++) for (int i = 0; i <= MALHA_L; i++, n++) {
    float u = (float)i / MALHA_L * p->l, w = (float)j / MALHA_A * p->a, x = p->x + u, y = p->y + w, s = 1;
    if (p->mira != 3) s = ((x - p->boca[0]) * ex + (y - p->boca[1]) * ey) / q;
    if (p->mira == 2) s = (s - 0.10f) / 0.50f;
    s = s < 0 ? 0 : s > 1 ? 1 : s;
    if (p->mira == 2) s = s * s * (3 - 2 * s);
    float f = so_alvo ? SDL_clamp((s - 0.55f) / 0.3f, 0, 1) : 1;
    uint8_t b = (uint8_t)(255 * f);
    /* a beirada do quadro que ficaria a mostra nao sai do lugar: o clarao do chao nao pode acabar numa linha reta */
    float bx = leva[0] > 0 ? SDL_min(1, u / 300) : 1, by = SDL_min(1, (leva[1] < 0 ? p->a - w : w) / 160);
    SDL_Vertex c = { { (x0 + (x + leva[0] * s * bx) * k) * e, (y0 + (y + leva[1] * s * by) * k) * e }, { b, b, b, 255 }, { (u < 0.5f ? 0.5f : u > p->l - 0.5f ? p->l - 0.5f : u) / tl, w / ta } };
    v[0][n] = v[1][n] = c;
    v[1][n].tex_coord.x += (float)p->l / tl;
    if (i < MALHA_L && j < MALHA_A && (!so_alvo || s > 0.55f)) { int a = n, b = n + MALHA_L + 1, o[6] = { a, a + 1, b, a + 1, b + 1, b }; memcpy(ordem + m, o, sizeof o); m += 6; }
  }
  SDL_Renderer* r = tela_quem_desenha();
  SDL_SetTextureAlphaMod(p->f.t, 255); SDL_SetTextureColorMod(p->f.t, 255, 255, 255);
  SDL_SetTextureBlendMode(p->f.t, SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE_MINUS_SRC_COLOR, SDL_BLENDOPERATION_ADD, SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD));
  SDL_RenderGeometry(r, p->f.t, v[1], n, ordem, m);
  SDL_SetTextureBlendMode(p->f.t, SDL_BLENDMODE_ADD);
  SDL_RenderGeometry(r, p->f.t, v[0], n, ordem, m);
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
    memset(leva, 0, sizeof leva); levas = 1;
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

/* para onde vai o golpe: o meio do corpo de quem foi escolhido (ou os pes, quando o efeito nasce no chao). Com varios alvos, o meio deles */
static void aponta(int na_equipe, int nos_monstros) {
  static const float meio[LUGARES][2] = { { 1137, 409 }, { 1386, 472 }, { 1554, 538 }, { 403, 424 }, { 623, 445 } }, pes[LUGARES][2] = { { 1133, 519 }, { 1366, 572 }, { 1531, 647 }, { 410, 548 }, { 410, 548 } };
  float v[10][2], x = 0, y = 0;
  int n = 0;
  bool chao = efeito.mira == 2 || (efeito.mira == 3 && nos_monstros);
  for (int i = 0; i < 4; i++) if (na_equipe >> i & 1) memcpy(v[n++], (chao ? pes : meio)[lugar_de(i)], sizeof v[0]);
  for (int i = 0; i < 6; i++) if (nos_monstros >> i & 1) {
    Inimigo* q = palco ? do_lugar(i) : NULL;
    if (q) { v[n][0] = q->x; v[n++][1] = q->y - (chao ? 0 : pecas[q->tipo].alto * q->e * 0.5f); }
    else if (!palco && i < 2) memcpy(v[n++], (chao ? pes : meio)[i == 1 ? CABECA : CONCHA], sizeof v[0]);
  }
  for (int i = 0; i < n; i++) { x += v[i][0] / n; y += v[i][1] / n; }
  memset(leva, 0, sizeof leva);
  levas = efeito.mira == 1 && n > 1 ? SDL_min(n, 6) : 1;
  if (levas == 1 && n) { v[0][0] = x; v[0][1] = y; }
  for (int i = 0; i < levas && n; i++) { leva[i][0] = v[i][0] - efeito.alvo[0]; leva[i][1] = v[i][1] - efeito.alvo[1]; }
  if (batalha_conta_golpes) printf("  alvo: equipe %x, inimigos %x, %d no total, ponto %.0f %.0f\n", na_equipe, nos_monstros, n, x, y);
}

bool luta3d_ativa(void) { return ativa; }
bool luta3d_ocupada(void) { return ativa && fase == CLIPE; }

void luta3d_golpe(int quem, int comando, int golpe, int na_equipe, int nos_monstros) {
  static const struct { int golpe; const char* nome; int bate; } lista[] = { { 0x83, "fire", 50 }, { 0x84, "bolt", 54 }, { 0x85, "ice", 70 }, { 0x86, "bio", 74 },
    { 0x87, "heal", 58 }, { 0x88, "confuser", 90 }, { 0x89, "xfer", 90 }, { 0x8a, "tek", 48 }, { 0x2d, "cure", 70 }, { 0x00, "mfire", 60 } };
  char c[64];
  if (!ativa) return;
  int alvo = -1, quantos = 0;
  for (int i = 0; i < 4; i++) if (na_equipe >> i & 1) { alvo = lugar_de(i); quantos++; }
  if (quem < 4) {
    if (comando != 0x1d && comando != 0x02) return;
    baniu = golpe == 0x89;
    for (size_t i = 0; i < SDL_arraysize(lista); i++) if (lista[i].golpe == golpe) {
      snprintf(c, sizeof c, "%s-%s", nome_lugar[lugar_de(quem)], lista[i].nome);
      comeca(c, lista[i].bate);
      if (golpe_partes && acao_de == lugar_de(quem)) aponta(na_equipe, nos_monstros);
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
  if (partes) for (int i = 0; i < 3; i++) gira_parte(&corpo[i], QUADRO(corpo[i], relogio[i] += ritmo_de(i)));
  if (partes) { passa_reacoes(); ve_jeitos(); passa_status(); }
  if (whelk[0].f.p) gira_parte(&whelk[!cabeca], QUADRO24(espera_q));
  if (whelk_claro) whelk_claro--;
  if (whelk_dor.f.p) { int n = QUADRO24(++whelk_dor_q); if (n < whelk_dor.n) vai(&whelk_dor.f, n); else larga_parte(&whelk_dor); }
  if (fase == CLIPE && golpe_partes) {
    bool so_acao = !efeito.f.p || (acao_de == DO_WHELK && acao.n > efeito.n);
    int n = ++passo, k = QUADRO(acao, n);
    if (passo == TROCA && acao_de != DO_WHELK) relogio[acao_de] = passo;
    if (!so_acao) n = QUADRO(efeito, n); else n = k;
    if (n >= (so_acao ? acao.n : efeito.n)) {
      if (vencida) fase = FIM;             /* ele ja sumiu */
      else { larga_parte(&acao); golpe_partes = false; fase = PARADA; }
      larga_parte(&efeito);
    }
    else { if (n < efeito.n) vai(&efeito.f, n); if (k < acao.n) vai(&acao.f, k); }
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
      if (palco && q && !q->caiu) { q->claro = 10; if (q->acao == ESPERA_I && ritmo(3 + (int)(q - inimigo)) > 0) faz(q, DOR); /* parado ou de pedra: so o clarao */ }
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
      float fim = (DURA(acao) - passo) / TROCA;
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
    float ve = 1 - 0.68f * st_de[i][ST_INVISIVEL].op, sobe = st_de[i][ST_FLUTUA].op * (15 + 5 * sinf(espera_q * 0.05f)) * k, dupla = st_de[i][ST_IMAGEM].op * 0.34f * ve;
    float bx = x + dx + vai_x, by = dy - sobe;
    desenha_status(i, false, k, bx, dy, e);
    poe_tom(i);
    if (dupla > 0 && op < 1) for (int j = -1; j < 2; j += 2) desenha_parte(base, k, bx + j * (34 + 8 * sinf(espera_q * 0.07f)) * k, by, e, dupla * (1 - op), NULL, 0);
    if (op < 1) desenha_parte(base, k, bx, by, e, ve, luz, perto[!golpe_partes || i != acao_de]);
    if (op < 1 && jeito[i].op > 0 && jeito[i].op < 1 && base != &reage[i].p) desenha_parte(&jeito[i].p, k, bx, by, e, jeito[i].op * ve, luz, perto[1]);
    if (op < 1 && entra > 0 && entra < 1) desenha_parte(&reage[i].p, k, x + dx, by, e, entra * ve, luz, perto[1]);
    if (!ele) desenha_parte(&acao, k, x + dx, by, e, op * ve, luz, perto[0]);
    poe_tom(-1);
    desenha_status(i, true, k, bx, dy, e);
  }
  if (ele && !sumiu) desenha_parte(&acao, k, x + dx, dy, e, 1, luz, perto[1]);
  if (golpe_partes) for (int i = levas - 1; i >= 0; i--) desenha_efeito(k, x + dx, dy, e, leva[i], i > 0); /* varios alvos: um golpe so, e a ponta dele em cada um */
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

/* ---- o prologo ---- */

static const struct { int mapa; const char* nome; bool brasa; } quadro_pro[] = { { 0x12, "prologo-marcha", false } }; /* as outras cenas sao as do proprio jogo (Alysson, 01/01/2027) */
enum { MARCHA = 0 }; /* a caminhada na neve, em modo 7, no mesmo mapa do penhasco */
static Filme pro;
static int pro_mapa = -1, pro_q, pro_luz, pro_parado, pro_cena;
static SDL_Texture* floco;

static void prologo_fecha(void) { fecha(&pro); pro_mapa = -1; }

void prologo_depois(Console* jogo, int luz) {
  int mapa = par(0x1f64) & 0x1ff;
  bool campo = ram[0x1500] == 0x5c && ram[0x1503] == 0xc0 && jogo->video.modo == 1;
  if (pro_mapa >= 0 && (mapa != pro_mapa || !modo_magitek || (jogo->video.modo == 7) != (pro_cena == MARCHA))) prologo_fecha();
  if (pro_mapa < 0) {
    /* so nos primeiros minutos de um jogo novo: depois, estes lugares sao outros */
    bool marcha = jogo->video.modo == 7;
    if (!(campo || marcha) || !modo_magitek || luz > 0 || ram[0x021b] || ram[0x021c] > (marcha ? 9 : 2)) return;
    for (int i = 0; i < (int)SDL_arraysize(quadro_pro); i++) if (quadro_pro[i].mapa == mapa && (i == MARCHA) == marcha && abre(&pro, quadro_pro[i].nome)) { pro_mapa = mapa; pro_cena = i; pro_q = pro_parado = 0; break; }
    if (pro_mapa < 0) return;
  }
  pro_luz = luz;
  if (luz > 0 || pro_q) { vai(&pro, ++pro_q / 2); if (pro.acabou) pro_parado++; } /* 30 quadros por segundo */
}

static float acaso(int i, int k) { uint32_t h = (uint32_t)i * 374761393u + (uint32_t)k * 668265263u; h = (h ^ h >> 13) * 1274126177u; return (float)((h ^ h >> 16) & 0xffff) / 65536; }

/* neve, ou brasas em Vector: por cima do filme, para a imagem nunca parecer parada */
static void cai(bool brasa) {
  SDL_Renderer* r = tela_quem_desenha();
  float e = tela_por_unidade(), t = pro_q / 60.0f;
  if (!floco) {
    static uint32_t p[32 * 32];
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) { float d = hypotf(x - 15.5f, y - 15.5f) / 15.5f, a = d < 1 ? (1 - d) * (1 - d) * (1 + 2 * d) : 0; p[y * 32 + x] = (uint32_t)(255 * a) << 24 | 0xffffff; }
    floco = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 32, 32);
    if (!floco) return;
    SDL_UpdateTexture(floco, NULL, p, 128);
    SDL_SetTextureBlendMode(floco, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(floco, SDL_ScaleModeLinear);
  }
  SDL_SetTextureColorMod(floco, brasa ? 255 : 226, brasa ? 150 : 236, brasa ? 60 : 255);
  int n = brasa ? 46 : 210;
  for (int i = 0; i < n; i++) {
    float perto = acaso(i, 1); perto *= perto;
    float t_ = (brasa ? 2 : 3.2f) + perto * (brasa ? 4 : 9), anda = t * (brasa ? -(26 + 40 * perto) : 34 + 120 * perto), larg = tela_l + 80;
    float y = fmodf(acaso(i, 2) * 780 + anda, 780), x = fmodf(acaso(i, 3) * larg + t * (brasa ? 9 : -(14 + 40 * perto)) + 14 * sinf(t * (.6f + acaso(i, 4)) + i), larg);
    if (y < 0) y += 780;
    if (x < 0) x += larg;
    float op = (brasa ? .55f + .45f * sinf(t * (3 + 4 * acaso(i, 5)) + i) : .75f - .35f * perto) * pro_luz / 15;
    SDL_SetTextureAlphaMod(floco, (Uint8)(255 * SDL_clamp(op, 0, 1)));
    SDL_RenderCopyF(r, floco, NULL, &(SDL_FRect){ (x - 40) * e, (y - 30) * e, t_ * e, t_ * e });
  }
}

/* os creditos da marcha: a ordem e os tempos do original, medidos no jogo: um grupo a cada 281 quadros, a partir do 450 */
static const char* const credito[][5] = {
  { "Produção", "Producer", "Hironobu Sakaguchi" },
  { "Direção", "Director", "Yoshinori Kitase", "Hiroyuki Itou" },
  { "Programação principal", "Main Programmer", "Ken Narita", "Kiyoshi Yoshii" },
  { "Direção gráfica", "Graphic Director", "Tetsuya Takahashi", "Kazuko Shibuya" },
  { "Direção gráfica", "Graphic Director", "Hideo Minaba", "Tetsuya Nomura" },
  { "Música", "Music", "Nobuo Uematsu" },
  { "Design de imagem", "Image Designer", "Yoshitaka Amano" },
  { "Planejamento de batalha", "Battle Planner", "Yasuyuki Hasebe", "Akiyoshi Oota" },
  { "Planejamento de campo", "Field Planner", "Yoshihiko Maekawa", "Keita Etoh" },
  { "Planejamento de campo", "Field Planner", "Satoru Tsuji", "Hidetoshi Kezuka" },
  { "Planejamento de eventos", "Event Planner", "Tsukasa Fujita", "Keisuke Matsuhara" },
  { "Programação de efeitos", "Effect Programmer", "Hiroshi Harata", "Satoshi Ogata" },
  { "Programação de batalha", "Battle Programmer", "Akihiro Yamaguchi" },
  { "Programação de som", "Sound Programmer", "Minoru Akao" },
  { "Gráficos de efeitos", "Effect Graphic Designer", "Hirokatsu Sasaki" },
  { "Gráficos de campo", "Field Graphic Designer", "Takaharu Matsuo", "Yusuke Naora", "Nobuyuki Ikeda" },
  { "Gráficos de campo", "Field Graphic Designer", "Tomoe Inazawa", "Kaori Tanaka", "Takamichi Shibuya" },
  { "Gráficos de campo", "Field Graphic Designer", "Shinichirou Hamasaka", "Akiyoshi Masuda" },
  { "Gráficos de monstros", "Monster Graphic Designer", "Hitoshi Sasaki" },
  { "Gráficos de objetos", "Object Graphic Designer", "Kazuhiro Ohkawa" },
  { "Engenharia de som", "Sound Engineer", "Eiji Nakamura" },
  { "Planejamento da nova versão", "Remake Planner", "Weimin Li", "Aiko Ito" },
  { "Tradução para o inglês", "Translator", "Ted Woolsey" },
};

static void creditos(bool traduzido) {
  int q = pro_q - 450, i = q / 281;
  if (q < 0 || i >= (int)SDL_arraysize(credito)) return;
  float t = q % 281, op = SDL_clamp(SDL_min(t, 228 - t) / 26, 0, 1) * pro_luz / 15, y = 36;
  if (op <= 0) return;
  for (int k = 0; k < 4; k++) {
    const char* s = credito[i][k ? k + 1 : !traduzido];
    float c = k ? 47 : 26;
    if (!s) break;
    for (int a = 0; a < 8; a++) escreve(k ? TITULO : FORTE, c, tela_l / 2 + 2.5f * cosf(a * .7854f), y + 2.5f * sinf(a * .7854f), CENTRO, alfa(0x70040812u, op), s);
    escreve(k ? TITULO : FORTE, c, tela_l / 2, y, CENTRO, alfa(k ? 0xfff4f6fbu : 0xffbfd2e0u, op), s);
    y += k ? 56 : 40;
  }
}

bool prologo_desenha(bool traduzido) {
  if (pro_mapa < 0) return false;
  caixa(0, 0, tela_l, 720, 0xff000000u);
  float e = tela_por_unidade(), s = pro_parado / 60.0f, z = 1 + .07f * s * s / (s * s + 1600), l = 1280 * z, a = 720 * z; /* parado, o filme ainda chega perto, bem devagar */
  float nasce = pro_cena == MARCHA ? SDL_clamp((pro_q - 40) / 210.0f, 0, 1) : 1; /* a marcha nasce do escuro, como no original */
  mostra(&pro, (SDL_FRect){ (tela_l - l) / 2 * e, (720 - a) * .6f * e, l * e, a * e }, nasce * nasce * pro_luz / 15);
  cai(quadro_pro[pro_cena].brasa);
  if (pro_cena == MARCHA) creditos(traduzido);
  return true;
}

void prologo_esquece(void) { prologo_fecha(); }
