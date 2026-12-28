#include "filtro.h"
#include <stdlib.h>
#include <string.h>

int filtro_atual, cores_atual;
const char *const filtro_nome[N_FILTROS] = { "Nítido", "Suave", "Contornos lisos", "Linhas de TV", "TV de tubo" };
const char *const cores_nome[N_CORES] = { "Originais", "Vivas", "Quentes", "Suaves", "Sépia" };

/* linhas: vermelho, verde e azul de saida; colunas: os de entrada; 256 = 1 */
static const int matriz[N_CORES][3][3] = {
  { { 256, 0, 0 }, { 0, 256, 0 }, { 0, 0, 256 } },
  { { 324, -58, -10 }, { -24, 290, -10 }, { -24, -58, 338 } },
  { { 266, 8, 0 }, { 4, 248, 0 }, { 0, 6, 210 } },
  { { 205, 40, 7 }, { 17, 228, 7 }, { 17, 40, 195 } },
  { { 101, 197, 48 }, { 89, 176, 43 }, { 70, 137, 34 } } };
static const int ganho[N_FILTROS] = { 256, 256, 256, 292, 300 };

bool filtro_muda_cores(void) { return cores_atual || ganho[filtro_atual] != 256; }
void filtro_matriz(float m[9]) { /* por colunas, como o OpenGL quer */
  for (int i = 0; i < 9; i++) m[i] = (float)(matriz[cores_atual][i % 3][i / 3] * ganho[filtro_atual]) / 65536;
}

static inline int limita(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

void filtro_cores(const uint32_t* o, uint32_t* d, int n) {
  int m[3][3];
  for (int i = 0; i < 9; i++) m[i / 3][i % 3] = matriz[cores_atual][i / 3][i % 3] * ganho[filtro_atual] / 256;
  if (!filtro_muda_cores()) { if (d != o) memcpy(d, o, (size_t)n * 4); return; }
  for (int i = 0; i < n; i++) {
    int r = o[i] >> 16 & 255, g = o[i] >> 8 & 255, b = o[i] & 255;
    int x = limita((m[0][0] * r + m[0][1] * g + m[0][2] * b) >> 8), y = limita((m[1][0] * r + m[1][1] * g + m[1][2] * b) >> 8);
    d[i] = 0xff000000u | (uint32_t)x << 16 | (uint32_t)y << 8 | (uint32_t)limita((m[2][0] * r + m[2][1] * g + m[2][2] * b) >> 8);
  }
}

static void dobra(const uint32_t* o, int l, int a, uint32_t* d) {
  for (int y = 0; y < a; y++) {
    const uint32_t *p = o + y * l, *cima = y ? p - l : p, *baixo = y < a - 1 ? p + l : p;
    uint32_t *d0 = d + 4 * y * l, *d1 = d0 + 2 * l;
    for (int x = 0; x < l; x++) {
      uint32_t e = p[x], b = cima[x], h = baixo[x], q = p[x ? x - 1 : 0], f = p[x < l - 1 ? x + 1 : x];
      if (b != h && q != f) {
        d0[2 * x] = q == b ? q : e; d0[2 * x + 1] = b == f ? f : e;
        d1[2 * x] = q == h ? q : e; d1[2 * x + 1] = h == f ? f : e;
      } else d0[2 * x] = d0[2 * x + 1] = d1[2 * x] = d1[2 * x + 1] = e;
    }
  }
}

void filtro_contorno(const uint32_t* o, int l, int a, uint32_t* d) {
  static uint32_t* meio;
  static int cabe;
  if (4 * l * a > cabe) {
    uint32_t* novo = realloc(meio, (size_t)(4 * l * a) * 4);
    if (!novo) { memset(d, 0, (size_t)(16 * l * a) * 4); return; }
    meio = novo; cabe = 4 * l * a;
  }
  dobra(o, l, a, meio);
  dobra(meio, 2 * l, 2 * a, d);
}
