#include "conversa.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "dados.h"
#include "fala.h"
#include "menu.h"
#include "tela.h"

/* memoria do campo */
#define JANELA ram[0xba]        /* 1 aberta; 80 fechando */
#define TAMANHO ram[0xbb]       /* 0 a 5: quanto da janela ja abriu */
#define NO_ALTO (ram[0xbc] < 0x12)
#define SEM_MOLDURA ram[0x564]
#define TEXTO ram[0x568]
#define ESPERA ram[0xd3]        /* diferente de 0: parado ate o botao A */
#define LIMPANDO ram[0xcc]
#define PENDENTE ram[0xcf]      /* letra da palavra em espera; 80 se nao ha */
#define SOZINHA (ram[0x56c] & 0x80) /* passa sem esperar o botao */
#define ESCOLHA ram[0x56e]
#define ESCOLHAS ram[0x56f]
#define TITULO_ABERTO (ram[0x567] && ram[0x745])

#define LARGURAS 0x48fc0
#define PARES 0xdfa0
#define FIM_DA_LINHA 0xe0
#define VAZIO 0x7f
#define OPCAO 0xffff            /* marca de uma opcao de escolha */

static int par(int a) { return ram[a] | ram[a + 1] << 8; }
static int par_rom(int a) { return rom[a] | rom[a + 1] << 8; }

typedef struct { uint16_t c[4][80]; int n[4]; bool dura[4]; } Pagina; /* dura: a linha comeca numa quebra escrita no texto */
typedef struct {
  uint32_t pos;
  int paginas;
  int cf, x, linha;             /* os mesmos $CF e $BF do jogo, e a linha de $C1 */
  uint8_t espera[260];
  Pagina agora, antes;
} Leitura;

static uint8_t le(uint32_t p) { return p >= 0xc00000 && p < 0xf00000 ? rom[p - 0xc00000] : 0; }

static void pagina_nova(Leitura* l) { l->antes = l->agora; memset(&l->agora, 0, sizeof l->agora); l->x = 4; l->linha = 0; l->paginas++; }
static void linha_nova(Leitura* l) { l->x = 4; if (++l->linha == 4) pagina_nova(l); }

static void poe(Leitura* l, int c) {
  Pagina* p = &l->agora;
  if (p->n[l->linha] < 80) p->c[l->linha][p->n[l->linha]++] = (uint16_t)c;
}

static void letra(Leitura* l, int c) {
  int larg = rom[LARGURAS + c];
  if (((larg + l->x) & 255) >= FIM_DA_LINHA) { linha_nova(l); return; }
  poe(l, c);
  l->x = (l->x + larg) & 255;
}

static int largura_nome(const uint8_t* s, int n) {
  int w = 0;
  for (; n && *s != 0xff; n--) w += rom[LARGURAS + ((*s++ - 0x60) & 255)];
  return w;
}

static int largura_palavra(const Leitura* l) {
  int w = 0;
  bool inteira = l->cf == 0x80;
  for (uint32_t p = l->pos;; p++) {
    int c = le(p);
    if (c & 0x80) {
      const uint8_t* q = rom + PARES + 2 * (c & 0x7f);
      if (inteira) { if (q[0] == VAZIO) break; w += rom[LARGURAS + q[0]]; }
      inteira = true;
      if (q[1] == VAZIO) break;
      w += rom[LARGURAS + q[1]];
    } else if (c >= 0x20) {
      if (c == VAZIO) break;
      w += rom[LARGURAS + c];
    } else {
      if (!inteira) break;
      if (c >= 2 && c < 0x10) w += largura_nome(ram + 0x1602 + 37 * (c - 2), 6);
      if (c == 0x1a) w += largura_nome(rom + 0x12b301 + 13 * ram[0x583], 12);
      break;
    }
  }
  return w & 255;
}

static void pendente(Leitura* l) {
  int c = l->espera[l->cf];
  bool mais = l->espera[l->cf + 1];
  letra(l, c);
  if (mais) l->cf++; else { l->cf = 0x80; l->pos++; }
}

static void nome(Leitura* l, const uint8_t* s, int n) {
  int i = 0;
  for (; i < n && s[i] != 0xff; i++) l->espera[i] = (uint8_t)(s[i] - 0x60);
  l->espera[i] = 0;
  l->cf = 0;
}

/* Um passo do texto, igual ao do jogo. */
static bool passo(Leitura* l) {
  int w = largura_palavra(l), c, arg, n = 0;
  if (l->x + w > 255 || l->x + w >= FIM_DA_LINHA) { linha_nova(l); return true; }
  if (!(l->cf & 0x80)) { pendente(l); return true; }
  c = le(l->pos); arg = le(l->pos + 1);
  if (c & 0x80) { memcpy(l->espera, rom + PARES + 2 * (c & 0x7f), 2); l->espera[2] = 0; l->cf = 0; pendente(l); return true; }
  if (c >= 0x20) { letra(l, c); l->pos++; return true; }
  if (c >= 2 && c < 0x10) {
    nome(l, ram + 0x1602 + 37 * (c - 2), 6);
    pendente(l);
    return true;
  }
  switch (c) {
    case 0x00: pagina_nova(l); return false;
    case 0x01: linha_nova(l); l->agora.dura[l->linha] = true; l->pos++; break;
    case 0x10: case 0x12: l->pos++; break;
    case 0x11: case 0x16: l->pos += 2; break;
    case 0x13: pagina_nova(l); l->pos++; break;
    case 0x14: memset(l->espera, VAZIO, (size_t)arg); l->espera[arg] = 0; l->cf = 0; l->pos++; break;
    case 0x15: poe(l, OPCAO); letra(l, 0xff); l->pos++; break;
    case 0x19:
      for (int i = 0; i < 7; i++) if (n || ram[0x755 + i]) l->espera[n++] = (uint8_t)(ram[0x755 + i] + 0x54);
      l->espera[n] = 0; l->cf = 0;
      pendente(l);
      break;
    case 0x1a: nome(l, rom + 0x12b301 + 13 * ram[0x583], 12); pendente(l); break;
    case 0x1b: nome(l, rom + 0x26f568 + 4 * ram[0x584], 4); pendente(l); break;
    default: letra(l, (c - 0x1b) << 8 | arg); l->pos += 2;
  }
  return true;
}

static Leitura leitura;
static Pagina mostra, inteira;  /* o que se ve agora, e como a pagina vai ficar */
static bool sabe, titulo;       /* conversa entendida; nome do lugar na tela */
static float abre, some = 1, abre_titulo;
static char lugar[80];
static int lidos, perdidos;

static const char* texto_da_letra(int c) {
  if (c >= 0 && c < 256 && *letra_nova[1][c]) return letra_nova[1][c];
  switch (c) {
    case 0x6e: return "~"; case 0x6f: return "*"; case 0x70: return "@"; case 0x72: return "=";
    case 0x62: return "”"; case 0x73: return "“"; case 0x63: return "’";
    case VAZIO: case 0xff: return " ";
  }
  return c < 0x20 || c > 0x73 ? "" : letra_do_jogo(c + 0x60);
}

static bool no_campo(void) { return ram && menu_moderno && ram[0x1500] == 0x5c && ram[0x1503] == 0xc0; }

/* refaz a fala ate onde o jogo esta; false se nao chegou la */
static bool acompanha(void) {
  uint32_t alvo = ram[0xc9] | (uint32_t)par(0xca) << 8;
  int linha = par(0xc1) >> 9 & 3, n = par(0xd0);
  Leitura* l = &leitura;
  memset(l, 0, sizeof *l);
  l->x = 4; l->cf = 0x80;
  l->pos = (n >= par_rom(0xce600) ? 0xce0000u : 0xcd0000u) | (uint32_t)par_rom(0xce602 + (n * 2 & 0xffff));
  for (int i = 0; i < 6000; i++) {
    if (l->pos == alvo && l->cf == PENDENTE && l->linha == linha) return true;
    if (!passo(l)) return l->pos == alvo && !linha;
  }
  return false;
}

/* le adiante, ate a pagina virar */
static void completa(void) {
  static Leitura l;
  l = leitura;
  for (int i = 0; i < 2000 && l.paginas == leitura.paginas; i++) passo(&l);
  inteira = l.paginas == leitura.paginas ? mostra : l.antes;
  for (int i = 0; i < 4; i++) if (inteira.n[i] < mostra.n[i]) { inteira = mostra; return; }
}

static bool vazia(const Pagina* p) { return !(p->n[0] | p->n[1] | p->n[2] | p->n[3]); }

static void le_lugar(void) {
  uint32_t p = 0xcef100u + (uint32_t)par_rom(0x268400 + (ram[0x520] * 2 & 255));
  size_t n = 0;
  lugar[0] = 0;
  for (int c; (c = le(p)) && n < sizeof lugar - 9; p++) {
    int duas[2] = { c, 0 };
    if (c & 0x80) { duas[0] = rom[PARES + 2 * (c & 0x7f)]; duas[1] = rom[PARES + 2 * (c & 0x7f) + 1]; }
    else if (c < 0x20) { lugar[0] = 0; return; } /* algo alem de letras: fica o original */
    for (int k = 0; k < 2 && duas[k]; k++) n += (size_t)snprintf(lugar + n, sizeof lugar - n, "%s", texto_da_letra(duas[k]));
  }
}

const char* conversa_lugar(void) { le_lugar(); return lugar; }

void conversa_esquece(void) { sabe = titulo = false; abre = abre_titulo = 0; memset(&mostra, 0, sizeof mostra); }

void conversa_antes(void) { nucleo_quer_cena = no_campo() && (JANELA || TAMANHO || ram[0x745]); }

void conversa_depois(void) {
  nucleo_quer_cena = false;
  if (!no_campo()) { if (sabe || titulo) conversa_esquece(); return; }
  bool aberta = JANELA == 1;
  if (aberta && TEXTO) {
    sabe = acompanha();
    lidos++; perdidos += !sabe;
    if (sabe) {
      const Leitura* l = &leitura;
      if (!vazia(&l->agora)) { mostra = l->agora; completa(); }
      else if (ESPERA || LIMPANDO) mostra = inteira = l->antes;
      else memset(&mostra, 0, sizeof mostra);
      some = !ESPERA && LIMPANDO ? LIMPANDO / 9.0f : 1;
    }
  } else if (!JANELA && !TAMANHO) sabe = false;
  abre += ((aberta && sabe) - abre) * 0.3f;
  if (TITULO_ABERTO) { if (!titulo) le_lugar(); titulo = lugar[0]; } else titulo = false;
  abre_titulo += ((titulo && ram[0x567] > 8) - abre_titulo) * 0.2f;
}

void conversa_cena(uint32_t* imagem) {
  if (!sabe && !titulo) return;
  for (int y = 0; y < TELA_A; y++) if (nucleo_cena_tem[y]) memcpy(imagem + y * TELA_L, nucleo_cena[y], TELA_L * 4);
}

static void desenha_conversa(void) {
  static Fala f;
  int visto[4];
  float op = abre * abre * (3 - 2 * abre), l = tela_l - 150;
  if (l > 860) l = 860;
  const float a = 200, x = (tela_l - l) / 2, y = NO_ALTO ? 30 - (1 - op) * 24 : 720 - 34 - a + (1 - op) * 24;
  const Cor sombra = alfa(0xb0060818u, op), nada = 0x00060818u;
  if (SEM_MOLDURA) { /* a abertura: so o texto, sobre uma sombra que se desfaz para o lado do mapa */
    if (NO_ALTO) { degrade(0, 0, tela_l, y + a - 20, sombra, sombra, false); degrade(0, y + a - 20, tela_l, 90, sombra, nada, false); }
    else { degrade(0, y - 70, tela_l, 90, nada, sombra, false); degrade(0, y + 20, tela_l, 720 - y - 20, sombra, sombra, false); }
  }
  else latao(L_TEXTO, x, y, l, a, -1, op);
  bool opcoes = ESPERA && ESCOLHAS >= 2;
  memset(&f, 0, sizeof f);
  for (int i = 0; i < 4; i++) {
    visto[i] = mostra.n[i]; f.n[i] = inteira.n[i]; f.dura[i] = inteira.dura[i];
    for (int k = 0; k < f.n[i]; k++) {
      int c = inteira.c[i][k];
      const char* t = c == OPCAO ? "" : texto_da_letra(c);
      snprintf(f.s[i][k].t, sizeof f.s[i][k].t, "%s", t);
      f.s[i][k].cru = c == OPCAO ? FALA_OPCAO : *t ? -1 : c;
    }
  }
  const float margem = SEM_MOLDURA ? 0 : 66;
  fala_desenha(&f, visto, x + margem, y + 20, l - 2 * margem, a - 40, SEM_MOLDURA ? 46 : 40, op * some, opcoes ? ESCOLHA : -1);
  if (ESPERA && !opcoes && !SOZINHA && JANELA == 1) peca(P_SETA, x + l - 70, y + a - 52 + 4 * sinf(SDL_GetTicks() / 200.0f), 34, op);
}

void conversa_mostra(void) {
  printf("conversa: %d quadros, %d sem entender%s\n", lidos, perdidos, sabe ? "" : " (fechada)");
  for (int i = 0; sabe && i < 4; i++) {
    for (int k = 0; k < mostra.n[i]; k++) { const char* s = mostra.c[i][k] == OPCAO ? "<opcao>" : texto_da_letra(mostra.c[i][k]); printf("%s", *s ? s : "?"); }
    if (mostra.n[i]) puts("");
  }
}

void conversa_desenha(void) {
  if (abre_titulo > 0.01f) {
    float l = texto_largura(TITULO, 28, lugar) + 110;
    latao(L_COMANDO, (tela_l - l) / 2, 34, l, 58, -1, abre_titulo);
    escreve(TITULO, 28, tela_l / 2, 45, CENTRO, alfa(CREME, abre_titulo), lugar);
  }
  if (abre > 0.01f) desenha_conversa();
}
