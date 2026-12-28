/* Confere o video e o chip de som do programa (jogo/video.c e jogo/chip_som.c), sem ROM: memorias e registradores
 * sorteados, e um resumo de cada ponto da imagem e de cada amostra. confere_maquina CASOS [SEMENTE] escreve os resumos; os
 * de tests/gabaritos/maquina.txt (300 casos, semente 1) sao os do LakeSnes, gravados antes de ele sair do projeto.
 * So sorteia o que o jogo usa: modos 1, 2 e 7, sem $2133 e sem cores diretas; no modo 2, sem mosaico e so com colunas que
 * sobem e descem (a primeira coluna fica de fora: o console nao a inclina, e nos continuamos a reta).
 * Montar: make -C jogo build/confere_maquina */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../jogo/chip_som.h"
#include "../../jogo/video.h"

static uint32_t semente = 1;
static unsigned sorte(void) { semente ^= semente << 13; semente ^= semente >> 17; semente ^= semente << 5; return semente >> 3; }
static Video v;
static ChipSom c;

static int vez; /* a linha que esta passando */
static uint64_t soma;
static void junta(const void* d, size_t n) { const uint8_t* p = d; while (n--) soma = (soma ^ *p++) * 0x100000001b3u; }
static void registra(uint8_t reg, unsigned x) { video_escreve(&v, reg, (uint8_t)x, vez, false); }

static void imagem(unsigned caso) {
  static const uint8_t modos[4] = { 1, 1, 2, 7 };
  uint32_t linha[TELA_L];
  int modo = modos[caso % 4];
  vez = 0;
  video_liga(&v);
  registra(0x15, 0x80);
  for (int i = 0; i < 0x8000; i++) { unsigned x = sorte(), y = sorte() & 7 ? 0xffff : 0; if (i % 256 == 0) registra(0x16, i & 255), registra(0x17, i >> 8); x &= y; registra(0x18, x); registra(0x19, x >> 8); }
  registra(0x21, 0);
  for (int i = 0; i < 512; i++) registra(0x22, i & 1 ? sorte() & 127 : sorte());
  registra(0x02, 0); registra(0x03, 0);
  for (int i = 0; i < 544; i++) registra(0x04, sorte());
  for (int k = 0; k < 4; k++) registra((uint8_t)(0x07 + k), sorte());
  for (int k = 0; k < 2; k++) registra((uint8_t)(0x0b + k), sorte());
  if (modo == 2) for (int i = 0; i < 0x800; i++) { int a = (v.fundo[2].mapa + i) & 0x7fff; if (!(i >> 5 & 1)) { registra(0x16, a & 255); registra(0x17, a >> 8); registra(0x18, 0); registra(0x19, 0); } }
  for (int l = 1; l <= TELA_A; l++) {
    vez = l;
    if (l == 1 || sorte() % 6 == 0) {
      registra(0x00, sorte() % 16 ? sorte() & 15 : 0x80);
      registra(0x01, sorte());
      registra(0x05, (modo == 2 ? 0 : sorte() & 0xf8) | modo);
      registra(0x06, modo == 2 || sorte() & 1 ? 0 : sorte());
      for (uint8_t r = 0x0d; r <= 0x14; r++) if (modo != 2 || r < 0x11) { registra(r, sorte()); registra(r, sorte()); }
      registra(0x1a, sorte());
      for (uint8_t r = 0x1b; r <= 0x20; r++) { registra(r, sorte()); registra(r, sorte() & 1 ? 0 : sorte()); }
      for (uint8_t r = 0x23; r <= 0x2f; r++) registra(r, sorte());
      registra(0x30, sorte() & 0xfe); registra(0x31, sorte()); registra(0x32, sorte());
      registra(0x03, sorte() & 0x80); registra(0x02, sorte());
    }
    video_linha(&v, l, linha, NULL);
    for (int x = modo == 2 ? 8 : 0; x < (modo == 2 ? 248 : TELA_L); x++) { linha[x] &= 0xffffff; junta(&linha[x], 3); }
  }
}

static void som(void) {
  chip_liga(&c);
  for (int i = 0; i < 0x10000; i++) c.ram[i] = (uint8_t)sorte();
  /* blocos que quase sempre continuam, para as vozes nao pararem logo */
  for (int i = 0; i < 0x10000; i++) if (sorte() % 4) c.ram[i] &= 0xfe;
  for (int passo = 0; passo < 4000; passo++) {
    for (int k = sorte() % 4; k; k--) {
      unsigned qual = sorte() & 127, x = sorte();
      if (qual == 0x6c && sorte() % 8) x &= 0x3f;
      if (qual == 0x5c && sorte() % 4) x = 0;
      if (qual == 0x7d) x &= 1;
      chip_escreve(&c, 0xf2, (uint8_t)qual); chip_escreve(&c, 0xf3, (uint8_t)x);
    }
    chip_anda(&c, 256);
    junta(c.mistura, sizeof c.mistura); junta(c.reg, 128);
    if (passo % 256 == 0) junta(c.ram, 0x10000);
  }
}

int main(int n, char** a) {
  unsigned casos = n > 1 ? (unsigned)atoi(a[1]) : 100;
  if (n > 2) semente = (uint32_t)atoi(a[2]) | 1;
  for (unsigned k = 0; k < casos; k++) {
    uint64_t da_imagem;
    soma = 1; imagem(k); da_imagem = soma;
    soma = 1; som();
    printf("%u %016llx %016llx\n", k, (unsigned long long)da_imagem, (unsigned long long)soma);
  }
  return 0;
}
