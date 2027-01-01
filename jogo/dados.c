#include "dados.h"
#include <stdio.h>
#include <string.h>

const uint8_t* rom;
const uint8_t* ram;
const uint8_t* ficha;

Letras letra_nova;

#define ROM(endereco) (rom + ((endereco) - 0xC00000))

static char* rotativo(void) {
  static char b[32][160];
  static int k;
  return b[k = (k + 1) & 31];
}

/* fonte pequena do jogo -> UTF-8; os simbolos de tipo (espada, elmo...) ficam de fora */
const char* letra_do_jogo(int c) {
  static char um[2];
  if (*letra_nova[0][c & 255]) return letra_nova[0][c & 255];
  um[0] = c >= 0x80 && c <= 0x99 ? (char)('A' + c - 0x80) : c >= 0x9a && c <= 0xb3 ? (char)('a' + c - 0x9a)
        : c >= 0xb4 && c <= 0xbd ? (char)('0' + c - 0xb4) : 0;
  if (um[0]) return um;
  switch (c) {
    case 0xbe: return "!"; case 0xbf: return "?"; case 0xc0: return "/"; case 0xc1: return ":"; case 0xc2: return "\"";
    case 0xc3: return "'"; case 0xc4: return "-"; case 0xc5: return "."; case 0xc6: return ","; case 0xc7: return "..."; case 0xc8: return ";"; case 0xc9: return "#";
    case 0xca: return "+"; case 0xcb: return "("; case 0xcc: return ")"; case 0xcd: return "%"; case 0xd3: return "\""; case 0xd5: return ">";
    case 0x01: case 0xfe: case 0xff: return " ";
  }
  return "";
}

static const char* texto(const uint8_t* p, int n) {
  char* s = rotativo();
  size_t t = 0;
  for (int i = 0; i < n; i++) {
    const char* l = letra_do_jogo(p[i]);
    size_t k = strlen(l);
    if (t + k < 159) { memcpy(s + t, l, k); t += k; }
  }
  while (t && s[t - 1] == ' ') t--;
  s[t] = 0;
  while (*s == ' ') s++;
  return s;
}

static const char* desc(uint32_t ponteiros, uint32_t base, int i) {
  const uint8_t* q = ROM(ponteiros) + 2 * i;
  const uint8_t* p = ROM(base) + (q[0] | q[1] << 8);
  int n = 0;
  while (n < 150 && p[n]) n++;
  return texto(p, n);
}

const char* nome_item(int i) { return i == 0xff ? "" : texto(ROM(0xD2B300) + 13 * i, 13); }
const char* nome_magia(int i) { return i < 54 ? texto(ROM(0xE6F567) + 7 * i, 7) : ""; }
const char* nome_esper(int i) { return i < 27 ? texto(ROM(0xE6F6E1) + 8 * i, 8) : ""; }
const char* nome_monstro(int i) { return i < 384 ? texto(ROM(0xCFC050) + 10 * i, 10) : ""; }
const char* nome_lore(int i) { return i < 24 ? texto(ROM(0xE6F9FD) + 10 * i, 10) : ""; }
const char* nome_comando(int i) { return i < 30 ? texto(ROM(0xD8CEA0) + 7 * i, 7) : ""; }
/* A tabela do jogo so tem lugar para 10 letras, e a traducao aprovada pede mais: a interface mostra o nome inteiro. */
const char* nome_inteiro(const char* s) {
  static const char* const n[][2] = { { "Feixe Fogo", "Raio de Fogo" }, { "Feixe Raio", "Raio Elétrico" }, { "Feixe Gelo", "Raio de Gelo" }, { "Rajada Bio", "Rajada Tóxica" },
    { "Força Cura", "Força de Cura" }, { "Confusor", "Confusão" }, { "Banir", "Banimento" }, { "Míssil Tek", "Míssil Magitek" } };
  for (size_t i = 0; i < sizeof n / sizeof *n; i++) if (!strcmp(s, n[i][0])) return n[i][1];
  return s;
}
const char* nome_golpe(int i) { return i < 54 ? nome_magia(i) : i < 81 ? nome_esper(i - 54) : nome_inteiro(texto(ROM(0xE6F7B9) + 10 * (i - 81), 10)); }
const char* nome_espada(int i) { return i < 8 ? texto(ROM(0xCF3C40) + 12 * i, 12) : ""; }
const char* nome_danca(int i) { return i < 8 ? texto(ROM(0xE6FF9D) + 12 * i, 12) : ""; }
const char* nome_raro(int i) { return i < 20 ? texto(ROM(0xCEFBA0) + 13 * i, 13) : ""; }
const char* desc_espada(int i) { return i < 8 ? desc(0xCFFFAE, 0xCFFD00, i) : ""; }
const char* desc_blitz(int i) { return i < 8 ? desc(0xCFFF9E, 0xCFFC00, i) : ""; }
const char* desc_lore(int i) { return i < 24 ? desc(0xED7A70, 0xED77A0, i) : ""; }
const char* desc_raro(int i) { return i < 20 ? desc(0xCEFB60, 0xCEFCB0, i) : ""; }
const uint8_t* botoes_blitz(int i) { return ROM(0xC47A40) + 12 * i; }
int golpe_da_danca(int i, int k) { return ROM(0xCFFE80)[4 * i + k]; }
int golpe_da_raiva(int monstro, int k) { return ROM(0xCF4600)[2 * monstro + k]; }
int custo_golpe(int i) { return ROM(0xC46AC0)[14 * i + 5]; }
const uint8_t* dados_item(int i) { return ROM(0xD85000) + 30 * i; }
const char* texto_da_rom(uint32_t endereco, int n) { return texto(ROM(endereco), n); }
const char* desc_item(int i) { return i == 0xff ? "" : desc(0xED7AA0, 0xED6400, i); }
const char* desc_magia(int i) { return i < 54 ? desc(0xD8CF80, 0xD8C9A0, i) : ""; }
const char* desc_esper(int i) { return i < 27 ? desc(0xCFFE40, 0xCF3940, i) : ""; }
int custo_magia(int i) { return i < 54 ? ROM(0xC46AC0)[14 * i + 5] : 0; }

bool esper_ensina(int e, int k, int* magia, int* vel) {
  const uint8_t* p = ROM(0xD86E00) + 11 * e + 2 * k;
  if (e >= 27 || p[1] == 0xff) return false;
  *vel = p[0]; *magia = p[1];
  return true;
}

const char* bonus_esper(int e) {
  static const char* t[] = { "PV +10%", "PV +30%", "PV +50%", "PM +10%", "PM +30%", "PM +50%", "PV +100%", "", "",
    "Vigor +1", "Vigor +2", "Velocidade +1", "Velocidade +2", "Resistência +1", "Resistência +2", "Magia +1", "Magia +2" };
  int b = e < 27 ? ROM(0xD86E00)[11 * e + 10] : 0xff;
  return b < 17 ? t[b] : "";
}

int tipo_bonus(int e) {
  int b = e < 27 ? ROM(0xD86E00)[11 * e + 10] : 0xff;
  return b < 3 || b == 6 ? 1 : b < 6 ? 2 : b < 9 || b > 16 ? 0 : 3 + (b - 9) / 2;
}

bool pode_usar(int ator, int item) {
  return ator < 14 && item != 0xff && (ROM(0xD85000)[30 * item + 1 + ator / 8] >> (ator & 7) & 1);
}

int classe_item(int i) { return ROM(0xD85000)[30 * i] & 7; }
int forca_item(int i) { return ROM(0xD85000)[30 * i + 0x14]; }

static int palavra(const uint8_t* p) { return p[0] | p[1] << 8; }

/* os dois bits altos do maximo sao o bonus das reliquias (+25%, +50%, +12,5%) */
static int maximo(int v, int teto) {
  int b = v & 0x3fff;
  switch (v >> 14) { case 1: b += b / 4; break; case 2: b += b / 2; break; case 3: b += b / 8; break; }
  return b > teto ? teto : b;
}

bool pessoa(int i, Pessoa* p) {
  if (i < 0 || i > 15) return false;
  const uint8_t* d = ficha + 0x1600 + 37 * i;
  p->d = d; p->ator = d[0]; p->nivel = d[8];
  p->pv = palavra(d + 9); p->pvmax = maximo(palavra(d + 11), 9999);
  p->pm = palavra(d + 13); p->pmmax = maximo(palavra(d + 15), 999);
  p->estado = d[0x14]; p->esper = d[0x1e];
  p->retrato = (d[0x14] & 0x20) ? 15 : d[1] < 19 ? d[1] : d[0] < 14 ? d[0] : 14;
  p->atras = ficha[0x1850 + i] & 0x20;
  snprintf(p->nome, sizeof p->nome, "%s", texto(d + 2, 6));
  return true;
}

int aprendizado(int ator, int magia) {
  if (ator >= 12 || magia >= 54) return 0;
  int v = ram[0x1a6e + 54 * ator + magia];
  return v > 100 ? 100 : v;
}

void retrato(int n, uint32_t* s) {
  /* coluna e linha de cada um dos 25 blocos de 8x8, na ordem da ROM */
  static const uint8_t lugar[25] = { 0, 1, 2, 3, 10, 11, 12, 13, 4, 9, 14, 19, 24, 20, 21, 22, 5, 6, 7, 8, 15, 16, 17, 18, 23 };
  const uint8_t* cor = ROM(0xED5860) + 32 * n;
  for (int t = 0; t < 25; t++) {
    const uint8_t* b = ROM(0xED1D00) + 0x320 * n + 32 * t;
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
      int k = 7 - x;
      int v = (b[y * 2] >> k & 1) | (b[y * 2 + 1] >> k & 1) << 1 | (b[16 + y * 2] >> k & 1) << 2 | (b[17 + y * 2] >> k & 1) << 3;
      int c = palavra(cor + 2 * v);
      uint32_t r = c & 31, g = c >> 5 & 31, a = c >> 10 & 31;
      s[(lugar[t] / 5 * 8 + y) * 40 + lugar[t] % 5 * 8 + x] =
        v ? 0xff000000u | (r << 3 | r >> 2) << 16 | (g << 3 | g >> 2) << 8 | (a << 3 | a >> 2) : 0;
    }
  }
}

const char* tela_texto(int base, int c, int l, int n) {
  uint8_t t[32];
  for (int i = 0; i < n && i < 32; i++) t[i] = ram[base + l * 64 + (c + i) * 2];
  return texto(t, n);
}

int tela_paleta(int base, int c, int l) { return ram[base + l * 64 + c * 2 + 1] >> 2 & 7; }

bool nome_apagado(const char* nome, int largura) {
  if (!*nome) return false;
  for (int l = 0; l < 32; l++) for (int c = 1; c < 24; c++)
    if (tela_paleta(TELA_LISTA, c, l) == 2 && *letra_do_jogo(ram[TELA_LISTA + l * 64 + c * 2]) == *nome &&
        !strcmp(tela_texto(TELA_LISTA, c, l, largura), nome)) return true;
  return false;
}
