/* Confere o jogo em C do programa (jogo/motor_c.c) andando a partir de estados guardados, com o que a ROM fez a partir dos mesmos.
 *   confere_motor ROM GABARITO ESTADO.state...
 * Cada linha do gabarito: nome do estado, quadros, resumo da WRAM e resumo da imagem (- se a do original abre janelas um quadro
 * depois). Foram gravadas do original antes de o emulador sair do projeto; param no quadro em que ele se atrasava, porque o C
 * nao gasta tempo de processador. GABARITO = um numero: anda tantos quadros e escreve as linhas, para comparar dois commits.
 * Montar: make -C jogo build/confere_motor */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../jogo/motor_c.h"
#include "../../jogo/nucleo.h"

static uint8_t* le(const char* c, int* n) {
  FILE* f = fopen(c, "rb");
  uint8_t* d = malloc(4 << 20);
  if (!f) { perror(c); exit(1); }
  *n = (int)fread(d, 1, 4 << 20, f);
  fclose(f);
  return d;
}
/* Fora da conta: a pilha, que o C nao usa; sobras da leitura do controle; e a medida do tempo livre de cada quadro. */
static bool conta(unsigned a) { return (a < 0x1300 || a >= 0x1600) && a != 5 && a != 7 && a != 9 && a != 0xd && (a < 0x630 || a > 0x632); }
typedef struct { uint64_t wram, imagem; } Resumo;
static void junta(uint64_t* s, uint32_t v) { *s = (*s ^ v) * 0x100000001b3u; }
static void resume(Resumo* r, const uint8_t* ram, const uint32_t* px) {
  for (unsigned i = 0; i < 0x20000; i++) if (conta(i)) junta(&r->wram, ram[i]);
  for (int i = 0; i < TELA_A * TELA_L; i++) junta(&r->imagem, px[i] & 0xffffff);
}
static uint32_t botoes(int q) { /* anda para os quatro lados, com um A de vez em quando */
  static const uint32_t lado[4] = { B_DIR, B_BAIXO, B_ESQ, B_CIMA };
  return q % 48 < 32 ? lado[q / 48 % 4] : q % 48 >= 44 ? B_A : 0;
}
int main(int n, char** a) {
  if (n < 4) return 2;
  int t, falhas = 0, iguais = 0, sem = 0, livre = atoi(a[2]);
  uint8_t* rom = le(a[1], &t);
  Console* c = nucleo_cria(rom, (size_t)t);
  if (!c) return 1;
  for (int i = 3; i < n; i++) {
    char nome[200], linha[400], quem[200] = "", wram[40] = "", imagem[40] = "", w[40], m[40];
    const char* b = strrchr(a[i], '/');
    int quadros = livre;
    snprintf(nome, sizeof nome, "%s", b ? b + 1 : a[i]);
    if (strrchr(nome, '.')) *strrchr(nome, '.') = 0;
    if (!livre) {
      FILE* f = fopen(a[2], "r");
      if (!f) { perror(a[2]); return 2; }
      while (fgets(linha, sizeof linha, f) && (sscanf(linha, "%199s %d %39s %39s", quem, &quadros, wram, imagem) != 4 || strcmp(quem, nome))) *quem = 0;
      fclose(f);
      if (!*quem) { printf("%s: sem linha no gabarito\n", nome); sem++; continue; }
    }
    uint8_t* d = le(a[i], &t);
    motor_c_desliga(c);
    bool abriu = nucleo_carrega_estado(c, d, t) && motor_c_assume(c, rom);
    free(d);
    if (!abriu) { printf("%s: o jogo em C nao abre\n", nome); falhas++; continue; }
    Resumo r = { 1, 1 };
    for (int q = 0; q < quadros; q++) { nucleo_quadro(c, botoes(q)); resume(&r, c->ram, &c->imagem[0][0]); }
    snprintf(w, sizeof w, "%016llx", (unsigned long long)r.wram); snprintf(m, sizeof m, "%016llx", (unsigned long long)r.imagem);
    if (livre) { printf("%s %d %s %s\n", nome, quadros, w, m); continue; }
    if (strcmp(w, wram)) { printf("%s: memoria DIFERENTE em %d quadros\n", nome, quadros); falhas++; }
    else if (strcmp(imagem, "-") && strcmp(m, imagem)) { printf("%s: imagem DIFERENTE em %d quadros\n", nome, quadros); falhas++; }
    else iguais++;
  }
  if (!livre) printf("%d estados iguais ao original, %d diferentes, %d sem gabarito\n", iguais, falhas, sem);
  return falhas != 0;
}
