/* Tela larga, linha a linha. Entra em imagem.c. O desenho e o mesmo de video.c, pedido para outras colunas; com
 * largo_confere, as 240 do meio tambem sao comparadas com as da tela original. */
#include <math.h>
#include "largo.h"

int largo_quer;
bool largo_confere;
long largo_pontos, largo_erros;

/* configuracao de uma linha sem a janela de conversa: dos fundos a conta de cor, sem o modo 7 */
#define LIVRE_DE offsetof(Video, fundo)
#define LIVRE_N (offsetof(Video, giro) - LIVRE_DE)
typedef struct { uint8_t v[LIVRE_N]; bool tem; } Livre;
static void livre_guarda(Livre* l, const Video* v) { memcpy(l->v, (const uint8_t*)v + LIVRE_DE, LIVRE_N); l->tem = true; }
static void livre_poe(const Livre* l, Video* v) { memcpy((uint8_t*)v + LIVRE_DE, l->v, LIVRE_N); }

static bool linha_com_janela(const Video* v) { return v->fundo[0].mapa == 0x4000 || v->fundo[2].mapa == 0x4400; }
static bool linha_livre(const Video* v, int linha) { return linha >= 9 && !linha_com_janela(v) && v->tela & 1; }

enum { NADA, CAMPO, MUNDO };
#define LUZES 208                           /* linhas da lista de luz do campo, a partir da linha 8 da tela */

typedef struct {
  const Console* de;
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

static Lados* lados_de(const Console* s, bool cria) {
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
static void largo_prepara(const Console* s) {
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
  campo_fora(w, s->rom, l->fora);
}

/* ---- uma linha ---- */

/* celula de 8 x 8 do mapa inteiro, no formato da memoria de video */
typedef struct { const uint8_t *ram, *grade; } Mapa;
static uint16_t celula(const void* mapa, int i, int x, int y) {
  const uint8_t *w = ((const Mapa*)mapa)->ram, *grade = ((const Mapa*)mapa)->grade;
  const uint8_t* f = w + 0x10000;
  int cx = x >> 4 & w[0x86 + 2 * i], cy = (y >> 4 & w[0x87 + 2 * i]) | (i == 1 ? 0x40 : 0), k = (y >> 3 & 1) * 2 + (x >> 3 & 1);
  int c = grade[(i == 2 ? 0x8000 : 0) + cy * 256 + cx];
  if (i < 2) return (uint16_t)par(f + 0xc000 + 0x800 * i + 0x200 * k + 2 * c);
  int alto = (par(f + 0xd000 + (c & 0x3f)) & 0x1c) | (c & 0xc0) | (w[0x522] & 0x80) >> 2;
  return (uint16_t)(alto << 8 | ((c & 0x3f) * 4 + (k ^ c >> 6)));
}

static void fundo_do_campo(const Console* s, const Lados* l, int i, int y, int x0, int n, Faixa* f) {
  const Fundo* b = &s->video.fundo[i];
  static const uint16_t casa[3] = { 0x4800, 0x5000, 0x5800 };
  const Mapa mapa = { s->ram, l->grade };
  bool campo = l->parte == CAMPO && (b->mapa & ~0x400) == casa[i];
  int h = b->h, v = b->v;
  if (campo) { /* completa os 10 bits do registrador com a posicao conhecida */
    h = l->h[i] + ((h - l->h[i] + 512) & 1023) - 512;
    v = l->v[i] + ((v - l->v[i] + 512) & 1023) - 512;
  }
  video_fundo(&s->video, i, y, x0, n, h, v, campo ? celula : NULL, &mapa, f);
}

/* No voo, a nevoa do horizonte sao fileiras de 15 sprites iguais, de ponta a ponta. A fileira continua dos dois lados,
 * com a mesma inclinacao. */
static void continua_nevoa(const Video* v, int i, int y, int x0, int n, Faixa* f) {
  const uint16_t* a = v->lista + 2 * i;
  if (i > 113) return;
  for (int k = 0; k < 15; k++) if ((a[2 * k] & 255) != 8 + 16 * k || (v->lista_alta[(i + k) >> 2] >> ((i + k) & 3) * 2 & 3) != 2) return;
  int y0 = a[0] >> 8, d = (int8_t)((a[28] >> 8) - y0);
  for (int k = -LARGO_LADO / 16; k < 15 + LARGO_LADO / 16; k++) {
    if (k == 0) k = 15;
    int e = k < 0 ? 0 : 14, yk = y0 + (int)floor(d * k / 14.0 + 0.5);
    uint16_t um[2] = { (uint16_t)((yk & 255) << 8 | 8), a[2 * e + 1] };
    uint8_t alto = 2;
    video_figura(v, um, &alto, 16 * k, 0, y, x0, n, f);
  }
}

/* uma janela que cobre a tela de ponta a ponta cobre tambem os lados */
static void borda(int* e, int* d) { if (*e <= 8 && *d >= 0xf7) { *e = -9999; *d = 9999; } }

/* n colunas de uma linha, a partir da coluna x0 da tela original. */
static void desenha_trecho(const Console* s, const Lados* l, int linha, int x0, int n, uint32_t* d) {
  static Faixa f[5];
  const Video* v = &s->video;
  const int usa = v->tela | v->outra;
  for (int i = 0; i < 3; i++) if (usa >> i & 1 && video_bits(v, i)) { if (v->modo == 7) video_giro(v, linha, x0, n, &f[i]); else fundo_do_campo(s, l, i, linha, x0, n, &f[i]); }
  memset(f[4].cor, 0, sizeof f[4].cor);
  if (usa >> C_FIGURAS & 1) for (int i = 127; i >= 0; i--) {
    if (l->parte == CAMPO) for (int k = 0; k < 2; k++) video_figura(v, l->fora[k].oam, l->fora[k].alto, l->fora[k].desvio, i, linha - 1, x0, n, &f[4]);
    if (l->parte == MUNDO) continua_nevoa(v, i, linha - 1, x0, n, &f[4]);
    video_figura(v, v->lista, v->lista_alta, 0, i, linha - 1, x0, n, &f[4]);
  }
  int j[4] = { v->janela[0], v->janela[1], v->janela[2], v->janela[3] };
  int k = linha - 8;
  /* so quando a janela 2 desta linha e mesmo a da luz */
  if (l->luz && k >= 0 && k < LUZES && prende(l->luz_e[k], 0, 255) == j[2] && prende(l->luz_d[k], 0, 255) == j[3]) { j[2] = l->luz_e[k]; j[3] = l->luz_d[k]; }
  borda(&j[0], &j[1]); borda(&j[2], &j[3]);
  video_mistura(v, f, x0, n, j, d, NULL);
  for (int x = x0; x < 8 && x < x0 + n; x++) if (x < l->mapa_e) d[x - x0] = 0xff000000u;
  for (int x = x0 > 248 ? x0 : 248; x < x0 + n; x++) if (x >= l->mapa_d) d[x - x0] = 0xff000000u;
}

/* Os dois lados da linha, so ate onde a janela mostra (e duas colunas a mais, que os filtros misturam). O meio e a imagem
 * original, posta por largo_pega; para conferir, sai tudo, com o meio sem os limites do console. */
static void desenha_linha(const Console* s, const Lados* l, int linha, int x0, uint32_t* d) {
  if (largo_confere) { desenha_trecho(s, l, linha, x0, LARGO_L, d); return; }
  int de = prende(LARGO_LADO - l->lado - 2, 0, LARGO_L), ate = prende(LARGO_LADO + LARGO_MEIO + l->lado + 2, 0, LARGO_L);
  int meio = 8 - x0, fim = meio + LARGO_MEIO;
  if (meio > de) desenha_trecho(s, l, linha, x0 + de, meio - de, d + de);
  if (ate > fim) desenha_trecho(s, l, linha, x0 + fim, ate - fim, d + fim);
}

/* Chamada depois de a mesma linha ser desenhada; meio = as colunas originais. */
static void largo_linha(Console* s, int linha, const uint32_t* meio) {
  Video* v = &s->video;
  Lados* l = lados_de(s, false);
  if (!l || !l->parte) return;
  if (l->parte == CAMPO && linha_livre(v, linha)) livre_guarda(&l->livre, v);
  if (!l->lado && !largo_confere) return;
  uint32_t* d = l->px[linha - 1];
  int x0 = 8 - LARGO_LADO + l->desvio;
  if (v->apagado || (v->modo != 1 && v->modo != 2 && v->modo != 7)) { for (int k = 0; k < LARGO_L; k++) d[k] = 0xff000000u; return; }
  bool janela = l->parte == CAMPO && linha_com_janela(v);
  if (janela && l->livre.tem) { /* a janela de conversa tem o tamanho original; dos lados dela, a cena continua */
    Livre desta;
    livre_guarda(&desta, v);
    livre_poe(&l->livre, v);
    desenha_linha(s, l, linha, x0, d);
    livre_poe(&desta, v);
    return;
  }
  desenha_linha(s, l, linha, x0, d);
  if (!largo_confere || janela) return;
  for (int x = 8; x < 248; x++) { largo_pontos++; largo_erros += ((d[x - x0] ^ meio[x]) & 0xffffff) != 0; }
}

void largo_estreito(Quadro* q, const uint32_t* o) {
  q->lado = 0;
  for (int y = 0; y < TELA_A; y++) memcpy(q->px[y] + LARGO_LADO - 8, o + y * TELA_L, TELA_L * 4);
}

void largo_centro(const Quadro* q, uint32_t* d) {
  for (int y = 0; y < TELA_A; y++) memcpy(d + y * TELA_L, q->px[y] + LARGO_LADO - 8, TELA_L * 4);
}

void largo_pega(const Console* s, Quadro* q, const uint32_t* meio) {
  const Lados* l = lados_de(s, false);
  if (!l || !l->parte || !l->lado) { largo_estreito(q, meio); return; }
  q->lado = l->lado;
  memcpy(q->px, l->px, sizeof q->px);
  int k = LARGO_LADO - l->desvio;           /* onde fica a coluna 8 da tela original */
  for (int y = 0; y < TELA_A; y++) memcpy(q->px[y] + k, meio + y * TELA_L + 8, LARGO_MEIO * 4);
}
