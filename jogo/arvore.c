#include "arvore.h"
#include <stdio.h>
#include <string.h>
#include "dados.h"

#define TABELA (rom + 0x3f800)  /* "ARVORE01", 5 degraus, 14 x 4 de crescimento, 27 de indice e as arvores, de 32 bytes */
#define DEGRAUS (TABELA + 8)
#define INDICE (DEGRAUS + 5 + 14 * 4)
#define ARVORES (INDICE + 27)
#define PONTOS (ram + 0x1e1d)
#define ESCOLHA (ram + 0x1e70)
#define MARCA (ram + 0x1e7c)

bool arvore_ligada(void) { return rom && !memcmp(TABELA, "ARVORE01", 8); }
bool arvore_tem(int e) { return e >= 0 && e < 27 && arvore_ligada() && INDICE[e] != 0xff; }

static bool marca(void) { return !memcmp(MARCA, "ESP", 3); } /* sem ela o mod ainda vai zerar o progresso */
int arvore_pontos(int e) { return marca() ? PONTOS[e] : 0; }
int arvore_degrau(int nivel) { return DEGRAUS[nivel - 1]; }
static int nivel_de(int pontos) {
  int n = 1;
  while (n < ARVORE_MESTRE && pontos >= DEGRAUS[n]) n++;
  return n;
}
int arvore_nivel(int e) { return nivel_de(arvore_pontos(e)); }
int arvore_escolha(int e, int nivel) { return marca() ? ESCOLHA[4 * (nivel - 2) + e / 8] >> (e % 8) & 1 : 0; }

static const uint8_t* casa_de(int e, int casa) { return ARVORES + 32 * INDICE[e] + 4 * casa; }

static void efeito(const uint8_t* p, char* s, size_t n) {
  static const char* const nome[4] = { "magia", "resistência", "velocidade", "vigor" };
  static const struct { uint8_t tipo, valor; const char* texto; } liga[] = {
    { 0xb5, 0x10, "PV +12%" }, { 0xb5, 0x04, "PV +25%" }, { 0xb5, 0x08, "PV +50%" }, { 0xb5, 0x80, "PM +12%" }, { 0xb5, 0x20, "PM +25%" }, { 0xb5, 0x40, "PM +50%" },
    { 0x99, 0x04, "Metade do dano de raio" }, { 0x96, 0x04, "Raio cura em vez de ferir" }, { 0xb2, 0x06, "Imune a veneno e zumbi" },
    { 0xb3, 0x88, "Imune a silêncio e sono" }, { 0xb3, 0x30, "Imune a confusão e fúria" }, { 0xb4, 0x02, "Regeneração nas lutas" },
    { 0xb7, 0x20, "Magias pela metade do PM" }, { 0xb8, 0x02, "Contra-ataca golpes" }, { 0xb8, 0x40, "Protege aliados fracos" } };
  static const char* const elemento[8] = { "Fogo", "Gelo", "Raio", "Veneno", "Vento", "Sagrado", "Terra", "Água" };
  int t = p[0], v = p[1];
  *s = 0;
  if (t >= 0x40 && t <= 0x46 && !(t & 1)) snprintf(s, n, "+%d %s", v, nome[(t - 0x40) / 2]);
  else if (t == 0xc1) snprintf(s, n, "Golpes +%d%%", v * 25 / 2);
  else if (t == 0xc2) snprintf(s, n, "Curas +%d%%", v * 25 / 2);
  else if (t == 0xc3) { for (int k = 0; k < 8; k++) if (v == 1 << k) snprintf(s, n, "%s +25%%", elemento[k]); }
  else for (size_t k = 0; k < sizeof liga / sizeof *liga; k++) if (liga[k].tipo == t && liga[k].valor == v) snprintf(s, n, "%s", liga[k].texto);
  if (t && !*s) snprintf(s, n, "Efeito %02X:%02X", t, v); /* arvore de outra versao do mod */
}

const char* arvore_casa(int e, int casa) {
  static char b[8][120];
  static int k;
  char x[2][56];
  const uint8_t* p = casa_de(e, casa);
  char* s = b[k = (k + 1) & 7];
  efeito(p, x[0], sizeof x[0]);
  efeito(p + 2, x[1], sizeof x[1]);
  snprintf(s, sizeof b[0], "%s%s%s", x[0], *x[1] ? ", " : "", x[1]);
  return s;
}

bool esper_da(int e, int tipo) {
  if (!tipo) return true;
  if (!arvore_ligada()) return tipo_bonus(e) == tipo;
  if (!arvore_tem(e)) return false;
  int nivel = arvore_nivel(e);
  for (int n = 1; n <= nivel; n++) {
    const uint8_t* p = casa_de(e, n == 1 ? 0 : n == ARVORE_MESTRE ? 7 : 2 * n - 3 + arvore_escolha(e, n));
    for (int k = 0; k < 4; k += 2) {
      int t = p[k], v = p[k + 1], da = t == 0x40 ? 6 : t == 0x42 ? 5 : t == 0x44 ? 4 : t == 0x46 ? 3 : t == 0xb5 ? (v & 0x1c ? 1 : 2) : 0;
      if (da == tipo) return true;
    }
  }
  return false;
}

bool arvore_subiu(char* s, size_t n) {
  static int antes[27];
  static bool valendo; /* os pontos vistos eram desta partida */
  if (!arvore_ligada() || !marca()) { valendo = false; return false; }
  bool luta = ram[0x1500] == 0x5c && ram[0x1503] == 0xc1; /* fora dela, quem muda os pontos e um save ou estado carregado */
  int quantos = 0;
  char nomes[100] = "";
  for (int e = 0; e < 27; e++) {
    int agora = PONTOS[e], de = nivel_de(antes[e]), para = nivel_de(agora);
    if (valendo && luta && para > de && arvore_tem(e)) {
      size_t t = strlen(nomes);
      snprintf(nomes + t, sizeof nomes - t, "%s%s", quantos++ ? ", " : "", nome_esper(e));
      snprintf(s, n, para == ARVORE_MESTRE ? "%s agora é Mestre" : "%s chegou ao nível %d", nomes, para);
    }
    antes[e] = agora;
  }
  valendo = true;
  if (quantos > 1) snprintf(s, n, "Espers que subiram de nível: %s", nomes);
  return quantos > 0;
}
