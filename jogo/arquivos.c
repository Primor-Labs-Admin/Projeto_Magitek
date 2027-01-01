#include "arquivos.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#include "externo/stb_image.h"
#pragma GCC diagnostic pop

/* pacote: "MGK1", quantos; por arquivo: onde (u32), tamanho (u32), letras do nome (u16), nome; depois os arquivos */
typedef struct { uint32_t onde, tamanho; char* nome; } Item;
typedef struct { char caminho[1100]; int itens; Item* item; } Pacote;
static Pacote pacotes[12];
static int n_pacotes;

static uint32_t u32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

/* o indice do pacote, lido uma vez so; itens 0: nao ha pacote ali */
static const Pacote* pacote(const char* caminho) {
  for (int i = 0; i < n_pacotes; i++) if (!strcmp(pacotes[i].caminho, caminho)) return pacotes[i].itens ? &pacotes[i] : NULL;
  if (n_pacotes == 12 || strlen(caminho) >= sizeof pacotes[0].caminho) return NULL;
  Pacote* p = &pacotes[n_pacotes++];
  memset(p, 0, sizeof *p);
  strcpy(p->caminho, caminho);
  FILE* f = fopen(caminho, "rb");
  if (!f) return NULL;
  uint8_t c[10];
  fseek(f, 0, SEEK_END);
  long fim = ftell(f);
  rewind(f);
  int n = fread(c, 1, 8, f) == 8 && !memcmp(c, "MGK1", 4) ? (int)u32(c + 4) : 0;
  if (n > 0 && n < 20000 && (p->item = calloc((size_t)n, sizeof(Item)))) {
    int i = 0;
    for (; i < n; i++) {
      if (fread(c, 1, 10, f) != 10) break;
      size_t l = (size_t)(c[8] | c[9] << 8);
      Item* t = &p->item[i];
      t->onde = u32(c); t->tamanho = u32(c + 4);
      if (l > 200 || (long)t->onde > fim || (long)t->tamanho > fim - (long)t->onde || !(t->nome = calloc(1, l + 1)) || fread(t->nome, 1, l, f) != l) break;
    }
    if (i == n) p->itens = n; else fprintf(stderr, "pacote estragado: %s\n", caminho);
  }
  fclose(f);
  return p->itens ? p : NULL;
}

/* "X/luta3d/partes/a.mpg" pode estar em X/luta3d/partes.mgk (a.mpg) ou em X/luta3d.mgk (partes/a.mpg) */
static const Item* procura(const char* caminho, const Pacote** qual) {
  char c[1100];
  size_t n = strlen(caminho);
  if (n + 5 > sizeof c) return NULL;
  for (int vezes = 0; n-- > 1 && vezes < 2;) {
    if (caminho[n] != '/' && caminho[n] != '\\') continue;
    vezes++;
    memcpy(c, caminho, n);
    strcpy(c + n, ".mgk");
    const Pacote* p = pacote(c);
    if (p) for (int i = 0; i < p->itens; i++) if (!strcmp(p->item[i].nome, caminho + n + 1)) { *qual = p; return &p->item[i]; }
  }
  return NULL;
}

bool arq_tem(const char* caminho) {
  const Pacote* p;
  FILE* f = fopen(caminho, "rb");
  if (f) fclose(f);
  return f || procura(caminho, &p);
}

uint8_t* arq_le(const char* caminho, size_t* n) {
  long de = 0, t = -1;
  FILE* f = fopen(caminho, "rb");
  *n = 0;
  if (f) { if (!fseek(f, 0, SEEK_END)) t = ftell(f); }
  else {
    const Pacote* p;
    const Item* i = procura(caminho, &p);
    if (!i || !(f = fopen(p->caminho, "rb"))) return NULL;
    de = (long)i->onde; t = (long)i->tamanho;
  }
  uint8_t* d = t > 0 && !fseek(f, de, SEEK_SET) ? malloc((size_t)t + 1) : NULL;
  if (d && fread(d, 1, (size_t)t, f) != (size_t)t) { free(d); d = NULL; }
  fclose(f);
  if (d) { d[t] = 0; *n = (size_t)t; }
  return d;
}

void arq_lista(const char* pasta, void (*faz)(const char* nome)) {
  char c[1100];
  DIR* d = opendir(pasta);
  if (d) { for (struct dirent* e; (e = readdir(d));) faz(e->d_name); closedir(d); }
  if (snprintf(c, sizeof c, "%s.mgk", pasta) >= (int)sizeof c) return;
  const Pacote* p = pacote(c);
  if (p) for (int i = 0; i < p->itens; i++) faz(p->item[i].nome);
}

static uint32_t* para_argb(uint8_t* p, size_t n) { /* stb: R G B A em bytes */
  for (size_t i = 0; i < n; i++) { uint8_t r = p[4 * i]; p[4 * i] = p[4 * i + 2]; p[4 * i + 2] = r; }
  return (uint32_t*)(void*)p;
}

uint32_t* mgt_le(const uint8_t* d, size_t n, int* largura, int* altura) {
  if (n < 20 || memcmp(d, "MGT1", 4)) return NULL;
  uint32_t l = u32(d + 4), a = u32(d + 8), j = u32(d + 12);
  if (!l || !a || l > 16384 || a > 16384 || j > n - 16) return NULL;
  int x, y, q;
  uint8_t* p = stbi_load_from_memory(d + 16, (int)j, &x, &y, &q, 4);
  uLongf t = (uLongf)l * a;
  uint8_t* r = malloc(t);
  if (!p || !r || x != (int)l || y != (int)a || uncompress(r, &t, d + 16 + j, (uLong)(n - 16 - j)) != Z_OK || t != (uLongf)l * a) { free(p); free(r); return NULL; }
  for (size_t i = 0; i < t; i++) p[4 * i + 3] = r[i];
  free(r);
  *largura = x; *altura = y;
  return para_argb(p, t);
}

uint32_t* jpg_recorte(const uint8_t* d, size_t n, int* largura, int* altura) {
  int x, y, q;
  uint8_t* p = stbi_load_from_memory(d, (int)n, &x, &y, &q, 4);
  if (!p) return NULL;
  int l = x / 2;
  for (int j = 0; j < y; j++) for (int i = 0; i < l; i++) {
    uint8_t *s = p + 4 * ((size_t)j * x + i), *t = p + 4 * ((size_t)j * l + i), r = s[0], g = s[1], b = s[2], a = s[4 * l + 1];
    t[0] = b; t[1] = g; t[2] = r; t[3] = a;
  }
  *largura = l; *altura = y;
  return (uint32_t*)(void*)p;
}
