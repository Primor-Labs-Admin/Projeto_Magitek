#include "fala.h"
#include <stdio.h>
#include <string.h>
#include "dados.h"
#include "tela.h"

#define LARGURAS 0x48fc0
#define LETRAS 0x48e00          /* 11 linhas de 16 pontos */
enum { MENOR = 24, CORPO_NOME = 27, ALTURA_NOME = 35 };
#define ENTRELINHA 1.1f
#define OURO 0xffecc987u

typedef struct {
  int linha, de, ate, espacos;  /* letras de..ate da linha, e quantos espacos vinham antes */
  bool nova, opcao, nome;       /* comeca linha; traz a mao de escolha; e o nome de quem fala */
  int fila;
  float x;
} Palavra;
static Palavra pal[4 * 41];
static int n_pal;

static bool espaco(const Sinal* s) { return s->t[0] == ' '; }
static bool maiuscula(const Sinal* s) { /* com acento: C3 80 a C3 9E em UTF-8 */
  const uint8_t* t = (const uint8_t*)s->t;
  return t[0] == 0xc3 ? t[1] < 0x9f : t[0] >= 'A' && t[0] <= 'Z';
}
static bool minuscula(const Sinal* s) {
  const uint8_t* t = (const uint8_t*)s->t;
  return t[0] == 0xc3 ? t[1] >= 0x9f : t[0] >= 'a' && t[0] <= 'z';
}

/* "LOCKE: ..." ou uma linha so com "Garota:": quantas letras tem o nome, com os dois pontos */
static int quem_fala(const Fala* f, int l, int de) {
  int i = de, n = f->n[l];
  while (i < n && i - de < 14 && (maiuscula(&f->s[l][i]) || espaco(&f->s[l][i]))) i++;
  if (i > de + 1 && i < n && f->s[l][i].t[0] == ':') return i + 1;
  while (n > de && espaco(&f->s[l][n - 1])) n--;
  if (n - de < 3 || n - de > 20 || f->s[l][n - 1].t[0] != ':') return 0;
  for (i = de; i < n; i++) if (f->s[l][i].cru == FALA_OPCAO || strchr(".!?", f->s[l][i].t[0])) return 0;
  return l < 3 && f->n[l + 1] ? n : 0;
}

/* devolve quantas palavras do comeco sao o nome de quem fala, que vai sozinho em cima */
static int separa(const Fala* f) {
  int titulo = 0, espacos = 0;
  n_pal = 0;
  for (int l = 0; l < 4; l++) {
    int i = 0, n = f->n[l];
    while (i < n && espaco(&f->s[l][i])) i++;
    if (i == n) continue;
    bool quebra = f->dura[l] && !minuscula(&f->s[l][i]);
    if (f->s[l][i].cru == FALA_OPCAO || !n_pal) quebra = true;
    espacos = !quebra; /* a janela original engole o espaco do fim da linha */
    int nome = quebra ? quem_fala(f, l, i) : 0;
    while (i < n) {
      if (espaco(&f->s[l][i])) { espacos++; i++; continue; }
      Palavra* p = &pal[n_pal++];
      *p = (Palavra){ .linha = l, .de = i, .espacos = espacos, .nova = quebra, .nome = i < nome };
      quebra = false; espacos = 0;
      if (f->s[l][i].cru == FALA_OPCAO) { p->opcao = true; p->de = ++i; while (i < n && espaco(&f->s[l][i])) p->de = ++i; }
      while (i < n && !espaco(&f->s[l][i]) && f->s[l][i].cru != FALA_OPCAO && !(p->nome && i == nome)) i++;
      p->ate = i;
      if (p->nome && !titulo && p == pal + n_pal - 1 && l == pal[0].linha && i == nome) titulo = n_pal;
    }
  }
  if (titulo && titulo < n_pal) pal[titulo].nova = true;
  return titulo < n_pal ? titulo : 0;
}

/* letra que nao existe nas nossas fontes: os pontos da ROM */
static float ponto_a_ponto(int c, float x, float y, float corpo, Cor cor, bool desenha) {
  float e = corpo / 15;
  int fim = 0;
  for (int j = 0; j < 11; j++) {
    int a = LETRAS + (c * 22 & 0xffff) + 2 * j, v = rom[a] | rom[a + 1] << 8;
    for (int i = 0; i < 16; i++) {
      int k = i;
      while (k < 16 && v >> (15 - k) & 1) k++;
      if (k > i) { if (desenha) caixa(x + i * e, y + (j + 3) * e, (k - i) * e, e, cor); i = k; if (k + 1 > fim) fim = k + 1; }
    }
  }
  const int w = rom[LARGURAS + (c & 255)];
  return (w > fim ? w : fim) * e;
}

/* escreve ate a letra "ate" e devolve a largura; op 0 so mede */
static float palavra(const Fala* f, const Palavra* p, int ate, float x, float y, float corpo, float op) {
  char t[330];
  const float x0 = x;
  const int fonte = p->nome ? FORTE : CORPO;
  if (p->opcao) x += corpo;
  for (int i = p->de; i < ate;) {
    size_t k = 0;
    int de = i;
    while (i < ate && f->s[p->linha][i].cru < 0) k += (size_t)snprintf(t + k, sizeof t - k, "%s", f->s[p->linha][i++].t);
    if (i > de) x += op > 0 ? escreve(fonte, corpo, x, y, ESQUERDA, alfa(p->nome ? OURO : CREME, op), t) : texto_largura(fonte, corpo, t);
    else x += ponto_a_ponto(f->s[p->linha][i++].cru, x, y, corpo, alfa(CREME, op), op > 0);
  }
  return x - x0;
}

/* poe as palavras em filas de ate larg; devolve quantas filas, e a largura de cada uma */
static int enfileira(const Fala* f, int de, float corpo, float larg, float* filas) {
  const float vao = texto_largura(CORPO, corpo, " ");
  int n = -1;
  float x = 0;
  for (int i = de; i < n_pal; i++) {
    Palavra* p = &pal[i];
    float l = palavra(f, p, p->ate, 0, 0, corpo, 0), antes = p->espacos * vao;
    if (n < 0 || p->nova || (p->espacos && x + antes + l > larg)) { if (++n == 16) return 99; x = antes = 0; }
    p->fila = n; p->x = x + antes;
    x += antes + l;
    filas[n] = x;
  }
  return n + 1;
}

static float mais_larga(const float* filas, int n) { float m = 0; for (int i = 0; i < n; i++) if (filas[i] > m) m = filas[i]; return m; }

void fala_desenha(const Fala* f, const int visto[4], float x, float y, float larg, float alt, int maior, float op, int escolha) {
  float filas[16] = { 0 };
  const int titulo = separa(f);
  if (!n_pal) return;
  if (titulo) alt -= ALTURA_NOME;
  int corpo = maior, n;
  while ((n = enfileira(f, titulo, corpo, larg, filas)), corpo > MENOR && (n * corpo * ENTRELINHA > alt || mais_larga(filas, n) > larg)) corpo--;
  /* a menor largura que da o mesmo numero de filas: a ultima nao fica com uma palavra so */
  float pouco = larg / 3, muito = larg;
  for (int i = 0; i < 8; i++) {
    float meio = (pouco + muito) / 2;
    int k = enfileira(f, titulo, corpo, meio, filas);
    if (k <= n && mais_larga(filas, k) <= meio) muito = meio; else pouco = meio;
  }
  n = enfileira(f, titulo, corpo, muito, filas);
  const float entre = corpo * ENTRELINHA;
  y += (alt - n * entre) / 2;
  if (titulo) {
    char t[80];
    size_t k = 0;
    const int l = pal[0].linha, de = pal[0].de;
    int ate = pal[titulo - 1].ate - 1; /* sem os dois pontos */
    for (int i = de; i < ate; i++) k += (size_t)snprintf(t + k, sizeof t - k, "%s", f->s[l][i].t);
    if (visto[l] > de) escreve(TITULO, CORPO_NOME, x + larg / 2, y, CENTRO, alfa(OURO, op), t);
    y += ALTURA_NOME;
  }
  /* as opcoes comecam todas no mesmo lugar */
  bool de_opcao[16] = { false };
  float bloco = 0;
  int o = 0;
  for (int i = titulo; i < n_pal; i++) if (pal[i].opcao && !pal[i].x) de_opcao[pal[i].fila] = true;
  for (int i = 0; i < n; i++) if (de_opcao[i] && filas[i] > bloco) bloco = filas[i];
  for (int i = titulo; i < n_pal; i++) {
    const Palavra* p = &pal[i];
    float px = x + (larg - (de_opcao[p->fila] ? bloco : filas[p->fila])) / 2 + p->x, py = y + p->fila * entre;
    int ate = visto[p->linha] < p->ate ? visto[p->linha] : p->ate;
    if (p->opcao && o++ == escolha && op > 0) mao(px + corpo * 0.75f, py + corpo * 0.62f, corpo * 1.35f, op);
    if (ate > p->de) palavra(f, p, ate, px, py, corpo, op);
  }
}
