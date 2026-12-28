/* Apoio de test_jogo_filtro.py: confere os filtros de jogo/filtro.c numa imagem sorteada. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../jogo/filtro.h"

enum { L = 37, A = 23 };
static uint32_t o[L * A], d[L * A], g[L * A * 16];

static uint32_t em(const uint32_t* p, int l, int a, int x, int y) {
  return p[(y < 0 ? 0 : y >= a ? a - 1 : y) * l + (x < 0 ? 0 : x >= l ? l - 1 : x)];
}

/* Scale2x pela definicao, um pixel de cada vez */
static uint32_t dobro(const uint32_t* p, int l, int a, int x, int y) {
  int i = x / 2, j = y / 2;
  uint32_t cima = em(p, l, a, i, j - 1), baixo = em(p, l, a, i, j + 1), esq = em(p, l, a, i - 1, j), dir = em(p, l, a, i + 1, j);
  uint32_t v = y & 1 ? baixo : cima, h = x & 1 ? dir : esq;
  return cima != baixo && esq != dir && v == h ? v : em(p, l, a, i, j);
}

int main(void) {
  static const uint32_t tinta[4] = { 0xff000000u, 0xffffffffu, 0xff3060c0u, 0xffc08020u };
  static uint32_t m[L * A * 4];
  srand(6);
  for (int i = 0; i < L * A; i++) o[i] = tinta[rand() % 4];

  filtro_cores(o, d, L * A);
  assert(!memcmp(o, d, sizeof o)); /* sem escolha, a imagem do jogo sai intacta */

  for (cores_atual = 0; cores_atual < N_CORES; cores_atual++) for (filtro_atual = 0; filtro_atual < N_FILTROS; filtro_atual++) {
    uint32_t p[2] = { 0xff000000u, 0xffffffffu };
    filtro_cores(p, p, 2);
    assert(p[0] == 0xff000000u);                  /* preto continua preto: os apagoes do jogo nao mudam */
    assert(p[1] >> 24 == 255 && (p[1] >> 8 & 255) > 230); /* e o branco continua claro */
    assert(filtro_nome[filtro_atual] && cores_nome[cores_atual]);
  }

  filtro_contorno(o, L, A, g);
  for (int y = 0; y < 2 * A; y++) for (int x = 0; x < 2 * L; x++) m[y * 2 * L + x] = dobro(o, L, A, x, y);
  for (int y = 0; y < 4 * A; y++) for (int x = 0; x < 4 * L; x++) assert(g[y * 4 * L + x] == dobro(m, 2 * L, 2 * A, x, y));
  puts("ok");
}
