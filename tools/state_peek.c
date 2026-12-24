/* Loads a Bancada .state into LakeSnes, runs a few frames, prints map, gil, steps, party and enemies in battle (ids only).
   Build: cc -O2 -std=gnu99 -w -Ioracle/lakesnes tools/state_peek.c oracle/lakesnes/*.c -lm -o /tmp/sp/state_peek
   Use: state_peek ROM state [frames_to_run] */
#include <stdio.h>
#include <stdlib.h>
#include "snes.h"
static uint8_t *slurp(const char *p, long *n) { FILE *f = fopen(p, "rb"); if (!f) { perror(p); exit(1); } fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *b = malloc(*n + 1); fread(b, 1, *n, f); fclose(f); return b; }
static int le(const uint8_t *w, int p) { return w[p] | w[p+1] << 8; }
int main(int c, char **v) {
  long rn, sn; uint8_t *rom = slurp(v[1], &rn), *st = slurp(v[2], &sn); Snes *s = snes_init();
  if (!snes_loadRom(s, rom, (int)rn) || !snes_loadState(s, st, (int)sn)) { puts("falha"); return 1; }
  for (int i = 0; i < (c > 3 ? atoi(v[3]) : 2); i++) snes_runFrame(s);
  const uint8_t *w = s->ram; printf("mapa=%d gil=%d passos=%d formacao=%d | grupo:", le(w, 0x82) & 0x3ff, le(w, 0x1860) | w[0x1862] << 16, le(w, 0x1866) | w[0x1868] << 16, le(w, 0x11e0));
  for (int i = 0; i < 16; i++) { int p = 0x1600 + 37*i; if (w[p] != 0xff && w[p] < 0x40) printf(" [slot%d ator%d nv%d]", i, w[p], w[p+8]); }
  printf(" | inimigos em batalha:");
  for (int i = 0; i < 6; i++) { int sl = 4 + i; if ((w[0x3aa0 + 2*sl] & 1) && le(w, 0x3bf4 + 2*sl) > 0) printf(" id=%d", le(w, 0x2001 + 2*i)); }
  puts(""); return 0;
}
