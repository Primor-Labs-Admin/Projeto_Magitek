#include "png.h"
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#define LADO_MAX 8192 /* as salas 3D usam ate isso */

static uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

static int paeth(int a, int b, int c) {
  int p = a + b - c, pa = abs(p - a), pb = abs(p - b), pc = abs(p - c);
  return pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
}

/* desfaz o filtro de cada linha, no lugar */
static int desfiltra(uint8_t* cru, int linha, int alto, int bpp) {
  uint8_t* cima = NULL;
  for (int y = 0; y < alto; y++) {
    uint8_t *l = cru + (size_t)y * (size_t)(linha + 1), f = *l++;
    if (f > 4) return 0;
    for (int i = 0; i < linha; i++) {
      int a = i >= bpp ? l[i - bpp] : 0, b = cima ? cima[i] : 0, c = cima && i >= bpp ? cima[i - bpp] : 0;
      l[i] = (uint8_t)(l[i] + (f == 1 ? a : f == 2 ? b : f == 3 ? (a + b) / 2 : f == 4 ? paeth(a, b, c) : 0));
    }
    cima = l;
  }
  return 1;
}

uint32_t* png_le(const uint8_t* d, size_t n, int* largura, int* altura) {
  static const uint8_t marca[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n' };
  if (n < 33 || memcmp(d, marca, 8) || be32(d + 8) != 13 || memcmp(d + 12, "IHDR", 4)) return NULL;
  uint32_t l = be32(d + 16), a = be32(d + 20);
  int bpp = d[25] == 6 ? 4 : d[25] == 2 ? 3 : 0;
  if (!l || !a || l > LADO_MAX || a > LADO_MAX || d[24] != 8 || !bpp || d[26] || d[27] || d[28]) return NULL;
  size_t linha = l * (size_t)bpp, total = (linha + 1) * a;
  uint8_t* cru = malloc(total);
  uint32_t* saida = malloc((size_t)l * a * 4);
  z_stream z = { 0 };
  int r = Z_DATA_ERROR;
  if (cru && saida && inflateInit(&z) == Z_OK) {
    z.next_out = cru; z.avail_out = (uInt)total;
    r = Z_OK;
    for (size_t p = 33; r == Z_OK && n - p >= 12; ) {
      uint32_t t = be32(d + p);
      if (t > n - p - 12) break;
      if (!memcmp(d + p + 4, "IDAT", 4)) { z.next_in = (Bytef*)(d + p + 8); z.avail_in = t; if (t) r = inflate(&z, Z_NO_FLUSH); }
      p += 12 + (size_t)t;
    }
    inflateEnd(&z);
  }
  if (r != Z_STREAM_END || z.total_out != total || !desfiltra(cru, (int)linha, (int)a, bpp)) { free(cru); free(saida); return NULL; }
  for (uint32_t y = 0; y < a; y++) {
    const uint8_t* q = cru + y * (linha + 1) + 1;
    for (uint32_t x = 0; x < l; x++, q += bpp)
      saida[(size_t)y * l + x] = (uint32_t)(bpp == 4 ? q[3] : 255) << 24 | (uint32_t)q[0] << 16 | (uint32_t)q[1] << 8 | q[2];
  }
  free(cru);
  *largura = (int)l; *altura = (int)a;
  return saida;
}
