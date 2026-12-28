/* Apoio de test_jogo_mods.py: le a pasta, faz as trocas "id=opcao" pedidas e mostra o resultado. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../jogo/mods.h"

int main(int c, char** v) {
  enum { N = 3145728 };
  uint8_t* rom = malloc(N);
  FILE* f = fopen(v[1], "rb");
  if (!rom || !f || fread(rom, 1, N, f) != N) return 2;
  fclose(f);
  const char* pastas[1] = { v[2] };
  char s[2000];
  mods_le(pastas, 1, rom, N);
  for (int i = 0; i < mods_recusados; i++) printf("recusado %s\n", mods_recusado[i]);
  for (int k = 3; k < c; k++) {
    char* o = strchr(v[k], '=');
    int ok = -1;
    s[0] = 0;
    for (int i = 0; i < mods_n; i++) if (!strncmp(mods[i].id, v[k], (size_t)(o - v[k])) && !mods[i].id[o - v[k]]) ok = mods_muda(i, atoi(o + 1), s, sizeof s);
    printf("muda %d %s\n", ok, s);
  }
  mods_escolhas(s, sizeof s, ',');
  printf("ligados %s\n", s);
  uint8_t* nova = mods_aplica(rom, N);
  for (int i = 0; i < N; i++) if (nova[i] != rom[i]) printf("byte %06x %02x\n", i, nova[i]);
  for (int i = 0; i < mods_n; i++) if (mods[i].erro[0]) printf("fora %s: %s\n", mods[i].id, mods[i].erro);
  static char letras[2][256][5];
  mods_letras(letras);
  for (int k = 0; k < 2; k++) for (int i = 0; i < 256; i++) if (*letras[k][i]) printf("letra %d %02x %s\n", k, i, letras[k][i]);
  free(nova);
  free(rom);
  return 0;
}
