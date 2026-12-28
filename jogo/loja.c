#include "loja.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "dados.h"
#include "menu.h"
#include "nucleo.h"
#include "tela.h"

/* memoria da loja */
#define ESTADO ram[0x26]
#define CURSOR ram[0x4b]
#define QUANTOS ram[0x28]
#define VENDE(i) ram[0x9d89 + (i)]          /* os 8 itens a venda */
#define PRECO(i) (ram[0x9f09 + 2 * (i)] | ram[0x9f0a + 2 * (i)] << 8)
#define GENTE(i) ram[0x9e09 + (i)]          /* quem ja entrou na historia; 80 ou mais encerra */
#define SERVE(i, k) ram[0xaa8d + 16 * (i) + (k)] /* 1 ja usa, 2 melhor, 3 pior, 4 igual */
#define BOLSA(i) ram[0x1869 + (i)]
#define BOLSA_N(i) ram[0x1969 + (i)]
#define LOJAS 0x47ac0                       /* 9 bytes por loja: tipo e 8 itens */
#define DADOS 0x185000                      /* 30 bytes por item */

enum { E_OPCOES = 0x25, E_COMPRA = 0x26, E_COMPRA_N = 0x27, E_PAUSA = 0x28, E_VENDA = 0x29, E_VENDA_N = 0x2a, E_VENDEU = 0x2b };

static uint32_t campo[TELA_L * TELA_A];
static bool tem_campo, dentro;
static float abre, abre_n, alto;
static int estado, antes, brilhou;          /* o ultimo estado conhecido e o que veio antes dele */
static int produto, topo, sai;              /* item em questao, primeira linha da bolsa */
static const char* recado;

static bool na_loja(void) { return ram && menu_moderno && ram[0x1500] == 0x5c && ram[0x1503] == 0xc3 && ram[0x200] == 3; }
static int gil(void) { return ram[0x1860] | ram[0x1861] << 8 | ram[0x1862] << 16; }
static int preco_venda(int item) { return (rom[DADOS + 30 * item + 0x1c] | rom[DADOS + 30 * item + 0x1d] << 8) / 2; }

static bool entrou(int quem) { return (ram[0x1edc] | ram[0x1edd] << 8) >> quem & 1; }
static int guardados(int item) {
  for (int i = 0; i < 256; i++) if (BOLSA(i) == item) return BOLSA_N(i);
  return 0;
}
static int vestidos(int item) { /* so de quem ja entrou, como o jogo conta */
  int n = 0;
  Pessoa p;
  for (int i = 0; i < 16; i++) if (entrou(i) && pessoa(i, &p) && p.ator < 14) for (int k = 0; k < 6; k++) n += p.d[0x1f + k] == item;
  return n;
}

void loja_esquece(void) { dentro = tem_campo = false; abre = abre_n = 0; estado = antes = 0; }
void loja_retoma(const uint32_t* fundo) { memcpy(campo, fundo, sizeof campo); tem_campo = true; }
void loja_lembra(const uint32_t* o) {
  if (dentro || !ram || ram[0x1500] != 0x5c || (ram[0x1503] != 0xc0 && ram[0x1503] != 0xee) || brilhou < 15) return;
  memcpy(campo, o, sizeof campo);
  tem_campo = true;
}
float loja_abertura(void) { return dentro ? 1 : 0; }

const uint32_t* loja_fundo(void) {
  if (!dentro) return NULL;
  if (!tem_campo) for (int i = 0; i < TELA_L * TELA_A; i++) campo[i] = 0xff141833u;
  return campo;
}

static const char* recusa(int item, int preco) {
  if (!classe_item(item) && guardados(item)) return "Um só já basta.";
  if (preco > gil()) return "Gil insuficiente.";
  return "Você já tem 99, não cabe mais.";
}

void loja_depois(int brilho) {
  brilhou = brilho;
  if (!na_loja()) {
    abre += (0 - abre) * 0.35f;
    if (dentro && (brilho == 15 || ram[0x1503] == 0xc3 || ++sai > 120)) { dentro = false; abre = abre_n = 0; estado = 0; }
    return;
  }
  sai = 0;
  if (!dentro) { dentro = true; estado = antes = 0; topo = 0; recado = ""; }
  int e = ESTADO;
  if (e >= E_OPCOES && e <= E_VENDEU && e != estado) {
    antes = estado; estado = e;
    if (e == E_PAUSA) recado = antes == E_COMPRA_N ? "Obrigado pela preferência!" : recusa(produto, PRECO(CURSOR & 7));
    if (e == E_VENDEU) recado = "Obrigado!";
    if (e == E_OPCOES) topo = 0;
  }
  bool sai_agora = e == 0xff || e == 1 || (e == 2 && estado == E_OPCOES);
  if (e == E_COMPRA || e == E_COMPRA_N) produto = VENDE(CURSOR & 7);
  if (e == E_VENDA || e == E_VENDA_N) produto = BOLSA(CURSOR);
  abre += ((estado && !sai_agora) - abre) * 0.25f;
  abre_n += ((e == E_COMPRA_N || e == E_VENDA_N) - abre_n) * 0.35f;
}

/* ---- desenho ---- */

typedef struct { float x, y, l, a, op; } Area;

static bool vendendo(void) { return estado == E_VENDA || estado == E_VENDA_N || estado == E_VENDEU; }
static bool escolhendo(void) { return estado == E_OPCOES; }

static void realce(float x, float y, float l, float a, float op, bool ativo) {
  degrade(x, y, l, a, alfa(0xa0c9a25eu, op * (ativo ? 0.8f + 0.2f * sinf(SDL_GetTicks() * 0.006f) : 0.4f)), alfa(0x18c9a25eu, op), true);
  caixa(x, y, 3, a, alfa(CREME, op * (ativo ? 1 : 0.5f)));
  if (ativo) mao(x + 27, y + a / 2, 30, op);
}

static void valor(float x, float y, int v, Cor c, float op) { /* alinhado a direita, com a moeda */
  char t[16];
  snprintf(t, sizeof t, "%d", v);
  escreve(FORTE, 21, x - 28, y, DIREITA, alfa(c, op), t);
  peca(P_MOEDA, x - 23, y + 2, 22, op);
}

static void linha(Area v, float y, float h, int item, int preco, int n, bool aqui, bool ativo, bool pode) {
  char t[12];
  if (aqui) realce(v.x + 18, y, v.l - 36, h - 4, v.op, ativo);
  if (item == 0xff) return;
  float q = pode ? 1 : 0.5f;
  icone_do_item(item, v.x + 50, y + h / 2 - 17, 30, v.op * q);
  escreve(CORPO, 22, v.x + 90, y + h / 2 - 16, ESQUERDA, alfa(pode ? CREME : APAGADO, v.op), nome_item(item));
  if (n >= 0) { snprintf(t, sizeof t, "×%d", n); escreve(CORPO, 19, v.x + v.l - 140, y + h / 2 - 14, DIREITA, alfa(SUAVE, v.op), t); }
  valor(v.x + v.l - 34, y + h / 2 - 15, preco, pode ? CREME : APAGADO, v.op);
}

static void desenha_lista(Area v) {
  static const char* aba[3] = { "Comprar", "Vender", "Sair" };
  static const char* const tipo[8] = { "Loja", "Armas", "Armaduras", "Itens", "Relíquias", "Vendedor", "Loja", "Loja" };
  latao(L_LOJA, v.x, v.y, v.l, v.a, -1, v.op);
  float x = v.x + v.l - 62, y = v.y + 26;
  int marcada = escolhendo() ? CURSOR : vendendo() || (estado == E_PAUSA && antes == E_VENDA_N) ? 1 : 0;
  escreve(TITULO, v.l < 500 ? 21 : 27, v.x + (v.l < 500 ? 50 : 62), v.y + (v.l < 500 ? 29 : 26), ESQUERDA, alfa(CREME, v.op), marcada == 1 ? "Sua bolsa" : tipo[rom[LOJAS + 9 * ram[0x201]] & 7]);
  for (int i = 2; i >= 0; i--) {
    float w = texto_largura(TITULO, 21, aba[i]);
    x -= w;
    if (i == marcada) {
      degrade(x - 12, y - 1, w + 24, 32, alfa(0x20c9a25eu, v.op), alfa(0xa0c9a25eu, v.op), false);
      caixa(x - 12, y + 31, w + 24, 2, alfa(0xffecc987u, v.op));
      if (escolhendo()) mao(x - 3, y + 16, 30, v.op);
    }
    escreve(TITULO, 21, x, y + 3, ESQUERDA, alfa(i == marcada ? CREME : SUAVE, v.op), aba[i]);
    x -= v.l < 500 ? 27 : 38;
  }
  degrade(v.x + 60, v.y + 68, v.l - 120, 1, alfa(LATAO, v.op), alfa(LATAO, 0.1f * v.op), true);
  y = v.y + 80;
  char t[20];
  if (vendendo()) {
    const float h = 42;
    const int cabem = 9;
    int cur = CURSOR, ultimo = 0;
    if (cur < topo) topo = cur;
    if (cur >= topo + cabem) topo = cur - cabem + 1;
    for (int i = 0; i < 256; i++) if (BOLSA(i) != 0xff) ultimo = i + 1;
    if (ultimo < cur + 1) ultimo = cur + 1;
    for (int i = 0; i < cabem && topo + i < 256; i++) {
      int k = topo + i;
      linha(v, y + i * h, h, BOLSA(k), BOLSA(k) == 0xff ? 0 : preco_venda(BOLSA(k)), BOLSA_N(k), k == cur, estado == E_VENDA, true);
    }
    if (ultimo > cabem) {
      float a = cabem * h - 6;
      caixa(v.x + v.l - 17, y, 2, a, alfa(COBRE, 0.5f * v.op));
      caixa(v.x + v.l - 17.5f, y + a * topo / ultimo, 3, a * cabem / ultimo, alfa(LATAO, v.op));
    }
  } else {
    const float h = 47;
    const uint8_t* loja = rom + LOJAS + 9 * ram[0x201] + 1;
    for (int i = 0; i < 8; i++) {
      if (loja[i] == 0xff) continue;
      if (escolhendo()) { /* o jogo ainda nao fez os precos: so a vitrine */
        icone_do_item(loja[i], v.x + 50, y + i * h + h / 2 - 17, 30, 0.6f * v.op);
        escreve(CORPO, 22, v.x + 90, y + i * h + h / 2 - 16, ESQUERDA, alfa(SUAVE, 0.7f * v.op), nome_item(loja[i]));
      } else linha(v, y + i * h, h, VENDE(i), PRECO(i), -1, i == (CURSOR & 7), estado == E_COMPRA, PRECO(i) <= gil());
    }
  }
  /* o dinheiro, gravado na chapa do pe */
  snprintf(t, sizeof t, "%d Gil", gil());
  escreve(FORTE, 17, v.x + v.l / 2, v.y + v.a - 11, CENTRO, alfa(0xfffff0c8u, v.op), t);
}

static int retrato_do_ator(int ator) {
  Pessoa p;
  for (int i = 0; i < 16; i++) if (entrou(i) && pessoa(i, &p) && p.ator == ator) return p.retrato;
  return ator < 14 ? ator : 14;
}

static void desenha_gente(Area v, float y) {
  static const char* const seta[5] = { "", "", "M12 20 L12 4 M5 11 L12 4 L19 11", "M12 4 L12 20 M5 13 L12 20 L19 13", "M5 9 L19 9 M5 15 L19 15" };
  static const Cor cor[5] = { 0, 0, COR_PV, COR_RUIM, SUAVE };
  int n = 0;
  while (n < 14 && GENTE(n) < 14) n++;
  if (!n) return;
  int por = n > 10 ? 7 : 5;
  float lado = (v.l - 52 - (por - 1) * 10) / por;
  if (lado > 66) lado = 66;
  for (int i = 0; i < n; i++) {
    int ator = GENTE(i), s = SERVE(CURSOR & 7, i);
    float x = v.x + 26 + i % por * (lado + 10), ly = y + i / por * (lado + 12);
    bool usa = pode_usar(ator, produto);
    caixa(x, ly, lado, lado, alfa(0x60060818u, v.op));
    retrato_desenha(retrato_do_ator(ator), x, ly, lado, v.op * (usa ? 1 : 0.22f));
    if (!usa || s < 1 || s > 4) continue;
    caixa(x, ly + lado, lado, 2, alfa(s == 1 ? LATAO : cor[s], v.op));
    caixa(x + lado - 20, ly + lado - 20, 20, 20, alfa(0xd0101330u, v.op));
    if (s == 1) escreve(FORTE, 17, x + lado - 10, ly + lado - 20, CENTRO, alfa(0xffecc987u, v.op), "E");
    else icone(seta[s], x + lado - 18, ly + lado - 18, 16, alfa(cor[s], v.op));
  }
}

static void desenha_detalhe(Area v) {
  char t[40];
  bool gente = !escolhendo() && !vendendo() && produto != 0xff && classe_item(produto) >= 1 && classe_item(produto) <= 5;
  int gentes = 0;
  while (gentes < 14 && GENTE(gentes) < 14) gentes++;
  float quer = gente ? 230 + 78 * ((gentes + (gentes > 10 ? 6 : 4)) / (gentes > 10 ? 7 : 5)) : escolhendo() || produto == 0xff ? 130 : 230;
  alto = alto < 1 ? quer : alto + (quer - alto) * 0.25f;
  latao(L_COMANDO, v.x, v.y, v.l, alto, -1, v.op);
  if (escolhendo() || produto == 0xff) {
    escreve(TITULO, 22, v.x + 28, v.y + 24, ESQUERDA, alfa(CREME, v.op), escolhendo() ? "Bem-vindo!" : "Nada aqui");
    escreve_quebrado(CORPO, 20, v.x + 28, v.y + 62, v.l - 56, alfa(SUAVE, v.op), escolhendo() ? "Escolha se quer comprar ou vender." : "Escolha um item da bolsa para vender.");
    return;
  }
  int c = classe_item(produto);
  icone_do_item(produto, v.x + 24, v.y + 20, 44, v.op);
  escreve(TITULO, 24, v.x + 80, v.y + 27, ESQUERDA, alfa(CREME, v.op), nome_item(produto));
  escreve_quebrado(CORPO, 19, v.x + 28, v.y + 74, v.l - 56, alfa(SUAVE, v.op), desc_item(produto));
  float y = v.y + 146;
  degrade(v.x + 26, y - 8, v.l - 52, 1, alfa(LATAO, 0.7f * v.op), alfa(LATAO, 0), true);
  bool forca = c >= 1 && c <= 4;
  const struct { const char* nome; int v; } dado[3] = { { "Na bolsa", guardados(produto) }, { "Em uso", vestidos(produto) }, { c == 1 ? "Ataque" : "Defesa", forca ? forca_item(produto) : 0 } };
  float w = (v.l - 52) / 3;
  for (int i = 0; i < 2 + forca; i++) {
    if (i == 1 && (c == 0 || c == 6)) continue; /* ninguem veste */
    escreve(CORPO, 16, v.x + 28 + i * w, y, ESQUERDA, alfa(LATAO, v.op), dado[i].nome);
    snprintf(t, sizeof t, "%d", dado[i].v);
    escreve(FORTE, 25, v.x + 28 + i * w, y + 18, ESQUERDA, alfa(CREME, v.op), t);
  }
  if (gente && alto > quer - 20) desenha_gente(v, y + 62);
}

static void desenha_quantos(float cx, float cy, float op) {
  if (op < 0.02f || produto == 0xff) return;
  op = op > 1 ? 1 : op;
  bool venda = vendendo();
  int preco = venda ? preco_venda(produto) : PRECO(CURSOR & 7), n = QUANTOS ? QUANTOS : 1;
  const float l = 380, a = 176, x = cx - l / 2, y = cy - a / 2 + (1 - op) * 16;
  char t[60];
  caixa(x - 6, y - 6, l + 12, a + 12, alfa(0x90060818u, op));
  latao(L_COMANDO, x, y, l, a, -1, op);
  escreve(TITULO, 21, x + l / 2, y + 16, CENTRO, alfa(CREME, op), venda ? "Vender quantos?" : "Comprar quantos?");
  snprintf(t, sizeof t, "%d", n);
  escreve(FORTE, 46, x + l / 2, y + 42, CENTRO, alfa(CREME, op), t);
  icone("M15 5 L8 12 L15 19", x + l / 2 - 78, y + 56, 24, alfa(LATAO, op));
  icone("M9 5 L16 12 L9 19", x + l / 2 + 54, y + 56, 24, alfa(LATAO, op));
  escreve(CORPO, 16, x + l / 2, y + 96, CENTRO, alfa(SUAVE, op), "Cima e baixo: de 10 em 10");
  degrade(x + 26, y + 124, l - 52, 1, alfa(LATAO, 0.7f * op), alfa(LATAO, 0), true);
  escreve(CORPO, 20, x + 30, y + 134, ESQUERDA, alfa(SUAVE, op), venda ? "Você recebe" : "Total");
  valor(x + l - 28, y + 133, preco * n, 0xffecc987u, op);
}

void loja_desenha(void) {
  if (!dentro || abre < 0.02f) return;
  float op = abre > 1 ? 1 : abre, margem = tela_l * 0.045f, vao = 34;
  if (margem > 90) margem = 90;
  float util = tela_l - 2 * margem - vao, l = util * 0.57f;
  if (l > 760) l = 760;
  float d = util - l;
  if (d > 520) { d = 520; margem = (tela_l - l - d - vao) / 2; }
  Area lista = { margem - (1 - op) * 40, 92, l, 500, op }, det = { margem + l + vao + (1 - op) * 40, 92, d, 500, op };
  desenha_lista(lista);
  desenha_detalhe(det);
  desenha_quantos(lista.x + l / 2, 350, abre_n * op);
  const char* s = escolhendo() ? "A  Escolher     B  Sair" : estado == E_COMPRA ? "A  Comprar     B  Voltar" : estado == E_VENDA ? "A  Vender     L R  Página     B  Voltar" : "A  Confirmar     B  Voltar";
  bool fala = estado == E_PAUSA || estado == E_VENDEU;
  if (fala) s = recado;
  float w = texto_largura(CORPO, 19, s) + 34;
  caixa(margem, 652, w, 32, alfa(0xc8101230u, op));
  caixa(margem, 652, 2, 32, alfa(LATAO, op));
  escreve(CORPO, 19, margem + 17, 657, ESQUERDA, alfa(fala ? 0xffecc987u : CREME, op), s);
}
