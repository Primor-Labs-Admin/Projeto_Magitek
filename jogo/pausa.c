#include "pausa.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "chamado.h"
#include "conversa.h"
#include "dados.h"
#include "menu.h"
#include "nucleo.h"
#include "sistema.h"
#include "tela.h"

/* ---- fichas ---- */

typedef struct {
  char marca[8];
  uint32_t crc, gil;               /* crc do estado de que esta ficha fala */
  int64_t quando;
  uint8_t horas, minutos, batalha, livre;
  int8_t rosto[4];
  uint8_t nivel[4];
  char lugar[80];
  uint32_t foto[TELA_L * TELA_A];
} Ficha;
static const char MARCA[] = "MGPONTO1"; /* os 8 primeiros bytes */

static char arq[N_PONTOS][1000], arq_ficha[N_PONTOS][1000];
static Ficha dado[N_PONTOS];
static bool tem[N_PONTOS], tem_ficha[N_PONTOS];

const char* pausa_arquivo(int i) { return arq[i]; }

bool pausa_tem(int i) {
  if (i >= 0) return tem[i];
  for (i = 0; i < N_PONTOS; i++) if (tem[i]) return true;
  return false;
}

const uint32_t* pausa_foto(int i) { return tem_ficha[i] ? dado[i].foto : NULL; }

static bool crc_do_arquivo(const char* c, uint32_t* crc) {
  FILE* f = fopen(c, "rb");
  if (!f) return false;
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  rewind(f);
  uint8_t* d = n > 0 && n < 16 << 20 ? malloc((size_t)n) : NULL;
  bool ok = d && fread(d, 1, (size_t)n, f) == (size_t)n;
  fclose(f);
  if (ok) *crc = crc32_de(d, (size_t)n);
  free(d);
  return ok;
}

void pausa_rele(void) {
  for (int i = 0; i < N_PONTOS; i++) {
    struct stat e;
    uint32_t crc;
    char antigo[1100];
    snprintf(antigo, sizeof antigo, "%s.anterior", arq[i]);
    tem_ficha[i] = false;
    tem[i] = !stat(arq[i], &e) || !stat(antigo, &e);
    if (!tem[i]) continue;
    Ficha* d = &dado[i];
    FILE* f = fopen(arq_ficha[i], "rb");
    tem_ficha[i] = f && fread(d, sizeof *d, 1, f) == 1 && !memcmp(d->marca, MARCA, 8) && crc_do_arquivo(arq[i], &crc) && crc == d->crc;
    if (f) fclose(f);
    if (tem_ficha[i]) d->lugar[sizeof d->lugar - 1] = 0;
    else { memset(d, 0, sizeof *d); d->quando = e.st_mtime; } /* ponto de antes das fichas, ou trocado por fora */
  }
}

void pausa_prepara(const char* pasta) {
  for (int i = 0; i < N_PONTOS; i++) { /* o primeiro e o ponto unico das versoes anteriores */
    char n[8] = "";
    if (i) snprintf(n, sizeof n, "-%d", i + 1);
    snprintf(arq[i], sizeof arq[i], "%s/ponto%s.state", pasta, n);
    snprintf(arq_ficha[i], sizeof arq_ficha[i], "%s/ponto%s.ficha", pasta, n);
  }
  pausa_rele();
}

void pausa_ficha(int i, uint32_t crc, const uint32_t* foto, bool batalha) {
  static Ficha d;
  memset(&d, 0, sizeof d);
  memcpy(d.marca, MARCA, 8);
  d.crc = crc;
  d.quando = time(NULL);
  d.batalha = batalha;
  d.gil = ram[0x1860] | ram[0x1861] << 8 | (uint32_t)ram[0x1862] << 16;
  d.horas = ram[0x1863]; d.minutos = ram[0x1864];
  bool mundo = ram[0x1503] == 0xee || (ram[0x1f64] | (ram[0x1f65] & 1) << 8) < 3;
  snprintf(d.lugar, sizeof d.lugar, "%s", mundo ? "Mapa do mundo" : conversa_lugar());
  memset(d.rosto, -1, sizeof d.rosto);
  for (int k = 0; k < 16; k++) { /* 1850: grupo nos bits 0 a 2, posicao nos bits 3 e 4 */
    Pessoa p;
    int v = ram[0x1850 + k];
    if (!(v & 0x40) || !(v & 7) || (v & 7) != ram[0x1a6d] || !pessoa(k, &p)) continue;
    d.rosto[v >> 3 & 3] = (int8_t)p.retrato;
    d.nivel[v >> 3 & 3] = (uint8_t)p.nivel;
  }
  memcpy(d.foto, foto, sizeof d.foto);
  char t[1100];
  snprintf(t, sizeof t, "%s.novo", arq_ficha[i]);
  FILE* f = fopen(t, "wb");
  if (f) {
    bool ok = fwrite(&d, sizeof d, 1, f) == 1;
    if (!fclose(f) && ok) troca_arquivo(t, arq_ficha[i]); /* sem ela o ponto continua valendo, so sem foto */
  }
  pausa_rele();
}

/* ---- comandos ---- */

enum { M_CONTINUAR, M_GUARDAR, M_CARREGAR, M_MAPA, M_SAIR, M_CHAMADO, M_INICIO, N_LISTA };
static const struct { const char *nome, *desc; } lista[N_LISTA] = {
  { "Continuar", "Volta ao jogo, exatamente onde parou." },
  { "Guardar ponto", "Guarda este instante, em qualquer lugar, até no meio da batalha." },
  { "Carregar ponto", "Volta a um dos três pontos guardados." },
  { "Mapa pequeno", "Mostra ou esconde o mapa do canto, a função original do Start aqui." },
  { "Guardar e sair", "Guarda este instante e fecha o programa." },
  { "Enviar chamado", CHAMADO_AJUDA },
  { "Menu inicial", "Mods e ajustes. A partida fica parada, à espera." } };

static bool aberta, pontos, do_inicio, perde, confirma, nada;
static int item, ponto = 0, segura;
static uint32_t antes;
static float entra;

bool pausa_aberta(void) { return aberta; }
void pausa_fecha(void) { aberta = false; }

bool pausa_pode(void) {
  if (!ram || ram[0x1500] != 0x5c || !menu_parado() || menu_pressa() > 1) return false;
  int m = ram[0x1503];
  /* nas outras telas (dar nome, escolher grupo, titulo) o Start e do jogo */
  return m == 0xc0 || m == 0xc1 || m == 0xee || (m == 0xc3 && (ram[0x200] == 0 || ram[0x200] == 3));
}

static bool mostra(int i) { return i == M_MAPA ? ram[0x1503] == 0xee : i == M_CARREGAR ? pausa_tem(-1) : true; }

static void abre_pontos(void) {
  pontos = true; confirma = nada = false; entra = 0;
  if (item == M_CARREGAR && !tem[ponto]) for (ponto = 0; ponto < N_PONTOS - 1 && !tem[ponto]; ) ponto++;
}

void pausa_abre(bool so_carregar, bool partida) {
  aberta = true; do_inicio = so_carregar; perde = partida;
  pontos = false; entra = 0; antes = ~0u; segura = 0;
  item = so_carregar ? M_CARREGAR : M_CONTINUAR;
  if (so_carregar) abre_pontos();
}

PedidoPausa pausa_quadro(uint32_t b, int* qual) {
  uint32_t novo = b & ~antes, dir = b & (B_CIMA | B_BAIXO | B_ESQ | B_DIR);
  antes = b;
  entra += (1 - entra) * 0.25f;
  segura = dir ? segura + 1 : 0;
  int d = (novo & dir) || (segura > 22 && segura % 6 == 0) ? (b & (B_BAIXO | B_DIR) ? 1 : b & (B_CIMA | B_ESQ) ? -1 : 0) : 0;
  if (!pontos) {
    if (d) do item = (item + d + N_LISTA) % N_LISTA; while (!mostra(item));
    if (novo & (B_B | B_START)) return PA_VOLTAR;
    if (!(novo & B_A)) return PA_NADA;
    switch (item) {
      case M_CONTINUAR: return PA_VOLTAR;
      case M_MAPA: return PA_MAPA;
      case M_CHAMADO: return PA_CHAMADO;
      case M_INICIO: return PA_INICIO;
      default: abre_pontos(); return PA_NADA;
    }
  }
  if (d) { ponto = (ponto + d + N_PONTOS) % N_PONTOS; confirma = nada = false; }
  if (novo & B_B) {
    if (confirma) { confirma = false; return PA_NADA; }
    if (do_inicio) return PA_VOLTAR;
    pontos = false; entra = 0;
    return PA_NADA;
  }
  if (!(novo & (B_A | B_START))) return PA_NADA;
  bool carrega = item == M_CARREGAR;
  if (carrega && !tem[ponto]) { nada = true; return PA_NADA; }
  if (!confirma && (carrega ? perde : tem[ponto])) { confirma = true; return PA_NADA; }
  confirma = false;
  *qual = ponto;
  return carrega ? PA_CARREGAR : item == M_SAIR ? PA_GUARDAR_E_SAIR : PA_GUARDAR;
}

/* ---- desenho ---- */

static void realce(float x, float y, float l, float a, float op) {
  degrade(x, y, l, a, alfa(0xa0c9a25eu, op * (0.8f + 0.2f * sinf(SDL_GetTicks() * 0.006f))), alfa(0x18c9a25eu, op), true);
  caixa(x, y, 3, a, alfa(CREME, op));
}

static void faixa(const char* s, Cor c, float op) {
  float l = texto_largura(CORPO, 19, s) + 40, x = tela_l / 2 - l / 2;
  caixa(x, 658, l, 34, alfa(0xe0101230u, op));
  caixa(x, 691, l, 1, alfa(LATAO, op));
  escreve(CORPO, 19, tela_l / 2, 664, CENTRO, alfa(c, op), s);
}

static void desenha_lista(float op) {
  int n = 0;
  for (int i = 0; i < N_LISTA; i++) n += mostra(i);
  float l = 340, a = 96 + 48 * n, x = tela_l / 2 - l / 2, y = 360 - a / 2 + (1 - op) * 14;
  latao(L_COMANDO, x, y, l, a, -1, op);
  escreve(TITULO, 27, tela_l / 2, y + 20, CENTRO, alfa(CREME, op), "Pausa");
  degrade(x + 28, y + 62, l - 56, 1, alfa(LATAO, 0.8f * op), alfa(LATAO, 0.1f * op), true);
  y += 76;
  for (int i = 0; i < N_LISTA; i++) {
    if (!mostra(i)) continue;
    if (i == item) { realce(x + 20, y, l - 40, 42, op); mao(x + 48, y + 21, 32, op); }
    escreve(TITULO, 21, x + 62, y + 8, ESQUERDA, alfa(i == item ? CREME : SUAVE, op), lista[i].nome);
    y += 48;
  }
  faixa(lista[item].desc, CREME, op);
}

static void curto(int f, float corpo, float x, float y, float larg, Cor c, const char* s) {
  float l = texto_largura(f, corpo, s);
  escreve(f, l > larg ? corpo * larg / l : corpo, x, y, ESQUERDA, c, s);
}

static void cartao(int i, float x, float y, float l, float op) {
  const Ficha* d = &dado[i];
  bool aqui = i == ponto, vale = tem[i] || item != M_CARREGAR;
  float forca = op * (vale ? 1 : 0.5f), a = 342, fl = l - 28, fa = fl * 0.73f;
  char t[60];
  if (aqui) caixa(x - 5, y - 5, l + 10, a + 10, alfa(CREME, op * (0.5f + 0.2f * sinf(SDL_GetTicks() * 0.006f))));
  latao(L_COMANDO, x, y, l, a, -1, op);
  caixa(x + 14, y + 14, fl, fa, alfa(0xc0060818u, op));
  if (tem_ficha[i]) { /* na batalha, so a arena, sem as janelas de baixo */
    float ha = d->batalha ? fl * 0.52f : fa;
    recorte_original(d->foto, (SDL_Rect){ 8, d->batalha ? 8 : 10, 240, d->batalha ? 142 : 204 }, x + 14, y + 14 + (fa - ha) / 2, fl, ha, forca * (aqui ? 1 : 0.75f));
  }
  else escreve(CORPO, 18, x + l / 2, y + 14 + fa / 2 - 12, CENTRO, alfa(APAGADO, op), tem[i] ? "Sem foto" : "Vazio");
  y += fa + 24;
  snprintf(t, sizeof t, "Ponto %d", i + 1);
  escreve(TITULO, 21, x + 16, y, ESQUERDA, alfa(aqui ? CREME : SUAVE, forca), t);
  if (!tem[i]) return;
  if (tem_ficha[i]) {
    snprintf(t, sizeof t, "%d:%02d", d->horas, d->minutos);
    escreve(FORTE, 18, x + l - 16, y + 3, DIREITA, alfa(0xffecc987u, forca), t);
    for (int k = 0, n = 0; k < 4; k++) if (d->rosto[k] >= 0) {
      float lado = 34, rx = x + 16 + n++ * (lado + 17), ry = y + a - fa - 24 - lado - 16;
      retrato_desenha(d->rosto[k], rx, ry, lado, forca);
      snprintf(t, sizeof t, "%d", d->nivel[k]);
      escreve(FORTE, 14, rx + lado + 2, ry + lado - 17, ESQUERDA, alfa(SUAVE, forca), t);
    }
  }
  snprintf(t, sizeof t, "%s%s", d->lugar, d->batalha ? *d->lugar ? ", em batalha" : "Em batalha" : "");
  if (*t) curto(CORPO, 18, x + 16, y + 29, l - 32, alfa(CREME, forca), t);
  time_t q = (time_t)d->quando;
  strftime(t, sizeof t, "%d/%m/%Y  %H:%M", localtime(&q));
  escreve(CORPO, 17, x + 16, y + 52, ESQUERDA, alfa(SUAVE, forca), t);
}

static void desenha_pontos(float op) {
  float l = tela_l - 60, x;
  if (l > 1010) l = 1010;
  x = (tela_l - l) / 2;
  float y = 128 + (1 - op) * 14;
  painel_nobre(x, y, l, 490, op);
  escreve(TITULO, 27, tela_l / 2, y + 44, CENTRO, alfa(CREME, op), lista[item].nome);
  float vao = 28, cl = (l - 82 - 44 - 2 * vao) / 3;
  if (cl > 262) cl = 262;
  x = tela_l / 2 - (3 * cl + 2 * vao) / 2;
  for (int i = 0; i < N_PONTOS; i++) cartao(i, x + i * (cl + vao), y + 84, cl, op);
  char t[120];
  bool carrega = item == M_CARREGAR;
  if (confirma) snprintf(t, sizeof t, carrega ? "O que você jogou desde o último ponto se perde. Aperte de novo para voltar ao ponto %d." : "O ponto %d já tem um jogo. Aperte de novo para trocar.", ponto + 1);
  else snprintf(t, sizeof t, "%s", nada ? "Este ponto está vazio." : carrega ? "A: voltar a este ponto      B: desistir" : "A: guardar aqui      B: desistir");
  faixa(t, confirma || nada ? 0xffecc987u : CREME, op);
}

void pausa_desenha(void) {
  if (!aberta) return;
  caixa(0, 0, tela_l, 720, 0x80060818u);
  if (pontos) desenha_pontos(entra); else desenha_lista(entra);
}
