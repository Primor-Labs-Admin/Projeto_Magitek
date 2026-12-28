#include "gravador.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "nucleo.h"
#include "sistema.h"

static char base[1024]; /* pasta/ff6-gravacao-AAAAMMDD-HHMM */
static FILE* f;
static int trecho, quadro, desde;
static uint32_t atual;
static char arquivo[200][32];
static int arquivos;
static char com_mods[4096];

void gravador_mods(const char* m) { snprintf(com_mods, sizeof com_mods, "%s", m); }

static void nota(const char* nome) { if (arquivos < 200) snprintf(arquivo[arquivos++], 32, "%s", nome); }

static bool motor_em_c;

static void solta(void) {
  static const char* nome[12] = { "B", "Y", "SELECT", "START", "UP", "DOWN", "LEFT", "RIGHT", "A", "X", "L", "R" };
  if (f && atual) {
    fprintf(f, "%d %d", desde, quadro);
    for (int b = 0; b < 12; b++) if (atual >> b & 1) fprintf(f, " %s", nome[b]);
    fputc('\n', f);
  }
}

static void termina(void) {
  if (!f) return;
  solta();
  fprintf(f, "# fim quadros=%d\n", quadro);
  fclose(f);
  f = NULL;
}

static bool escreve_arquivo(const char* nome, const uint8_t* d, int n) {
  char c[1100];
  snprintf(c, sizeof c, "%s/%s", base, nome);
  FILE* a = fopen(c, "wb");
  if (!a) return false;
  bool ok = fwrite(d, 1, (size_t)n, a) == (size_t)n;
  ok = !fclose(a) && ok;
  if (ok) nota(nome);
  return ok;
}

void gravador_trecho(const char* pasta, const char* tipo, const uint8_t* d, int n) {
  char nome[32], c[1100];
  termina();
  if (!trecho) {
    time_t t = time(NULL);
    char quando[32];
    strftime(quando, sizeof quando, "%Y%m%d-%H%M%S", localtime(&t));
    snprintf(base, sizeof base, "%s/ff6-gravacao-%s", pasta, quando);
    cria_pasta(pasta);
    if (cria_pasta(base)) { fprintf(stderr, "gravador: nao consegui criar %s\n", base); base[0] = 0; }
  }
  trecho++;
  quadro = desde = 0;
  atual = 0;
  if (!base[0] || trecho > 90) return;
  if (tipo) {
    snprintf(nome, sizeof nome, "trecho-%03d-inicio.%s", trecho, tipo);
    if (!escreve_arquivo(nome, d, n)) return;
  }
  snprintf(nome, sizeof nome, "trecho-%03d.txt", trecho);
  snprintf(c, sizeof c, "%s/%s", base, nome);
  f = fopen(c, "wb"); /* igual nos dois sistemas */
  if (!f) return;
  nota(nome);
  fprintf(f, "# Final Fantasy III USA 1.0, LakeSnes, inicio=%s\n# quadro inicial, quadro final (fora), botoes\n", tipo ? tipo : "frio");
  if (*com_mods) fprintf(f, "# mods: %s\n", com_mods);
  if (motor_em_c) fprintf(f, "# motor: C\n");
}

void gravador_motor(bool em_c) { motor_em_c = em_c; }

void gravador_quadro(uint32_t b) {
  if (b != atual) { solta(); atual = b; desde = quadro; }
  quadro++;
  if (f && quadro % 600 == 0) fflush(f);
}

static void p16(FILE* z, unsigned v) { fputc(v & 255, z); fputc(v >> 8 & 255, z); }
static void p32(FILE* z, uint32_t v) { p16(z, v & 0xffff); p16(z, v >> 16); }

void gravador_fecha(const uint8_t* save, int n) {
  if (!trecho || !base[0]) return;
  termina();
  escreve_arquivo("save-atual.srm", save, n);
  char c[1100];
  snprintf(c, sizeof c, "%s.zip", base);
  FILE* z = fopen(c, "wb");
  if (!z) return;
  uint32_t onde[200], crc[200], tam[200];
  bool ok = true;
  for (int i = 0; i < arquivos; i++) { /* sem compressao: os estados sao pequenos e o formato fica simples */
    snprintf(c, sizeof c, "%s/%s", base, arquivo[i]);
    FILE* a = fopen(c, "rb");
    uint8_t* d = NULL;
    long t = 0;
    if (a) {
      fseek(a, 0, SEEK_END); t = ftell(a); rewind(a);
      d = malloc((size_t)t + 1);
      if (!d || fread(d, 1, (size_t)t, a) != (size_t)t) ok = false;
      fclose(a);
    } else ok = false;
    if (!ok) { free(d); break; }
    onde[i] = (uint32_t)ftell(z); crc[i] = crc32_de(d, (size_t)t); tam[i] = (uint32_t)t;
    p32(z, 0x04034b50); p16(z, 20); p16(z, 0); p16(z, 0); p16(z, 0); p16(z, 0x21);
    p32(z, crc[i]); p32(z, tam[i]); p32(z, tam[i]); p16(z, (unsigned)strlen(arquivo[i])); p16(z, 0);
    fputs(arquivo[i], z); fwrite(d, 1, (size_t)t, z);
    free(d);
  }
  uint32_t dir = (uint32_t)ftell(z);
  for (int i = 0; ok && i < arquivos; i++) {
    p32(z, 0x02014b50); p16(z, 20); p16(z, 20); p16(z, 0); p16(z, 0); p16(z, 0); p16(z, 0x21);
    p32(z, crc[i]); p32(z, tam[i]); p32(z, tam[i]); p16(z, (unsigned)strlen(arquivo[i]));
    p16(z, 0); p16(z, 0); p16(z, 0); p16(z, 0); p32(z, 0); p32(z, onde[i]);
    fputs(arquivo[i], z);
  }
  uint32_t fim = (uint32_t)ftell(z);
  p32(z, 0x06054b50); p16(z, 0); p16(z, 0); p16(z, (unsigned)arquivos); p16(z, (unsigned)arquivos); p32(z, fim - dir); p32(z, dir); p16(z, 0);
  ok = !ferror(z) && ok;
  ok = !fclose(z) && ok;
  snprintf(c, sizeof c, "%s.zip", base);
  if (!ok) { remove(c); fprintf(stderr, "gravador: o pacote falhou; os arquivos soltos estao em %s\n", base); return; }
  /* o .zip tem tudo: os arquivos soltos so existiam para uma queda no meio nao perder a partida */
  for (int i = 0; i < arquivos; i++) { snprintf(c, sizeof c, "%s/%s", base, arquivo[i]); remove(c); }
#ifdef _WIN32
  _rmdir(base);
#else
  remove(base);
#endif
  printf("Gravacao: %s.zip\n", base);
}
