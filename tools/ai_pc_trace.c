/* Like ai_read_trace but logs, for each distinct (byte read, CPU k:pc) pair in the AI script area, one line.
   Used to find the AI interpreter code (opcode dispatch) in the ROM. Private output. Needs make_hooked_lakesnes.sh copy.
   Use: ai_pc_trace ROM trecho.txt OUT.txt */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "snes.h"
#include "cpu.h"
extern void (*g_rd_hook)(uint32_t, uint8_t);
static const char *BTN[12] = {"B","Y","SELECT","START","UP","DOWN","LEFT","RIGHT","A","X","L","R"};
static uint8_t *slurp(const char *p, long *n) { FILE *f = fopen(p, "rb"); if (!f) { perror(p); exit(1); } fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *b = malloc(*n + 1); fread(b, 1, *n, f); b[*n] = 0; fclose(f); return b; }
static Snes *S; static FILE *out; static int inb; static unsigned char seen[256][1<<16 >> 3 ? 1 : 1];
#define MAXP 20000
static uint32_t keyv[MAXP]; static int nk;
static void hook(uint32_t adr, uint8_t v) {
  uint32_t bank = adr >> 16, off = adr & 0xFFFF; if (!inb || !((bank == 0xCF) && off >= 0x8700)) return;
  uint32_t k = (v << 24) ^ ((uint32_t)S->cpu->k << 16) ^ S->cpu->pc; for (int i = 0; i < nk; i++) if (keyv[i] == k) return;
  if (nk < MAXP) keyv[nk++] = k; fprintf(out, "byte=%02x pc=%02x:%04x adr=%06x\n", v, S->cpu->k, S->cpu->pc, adr);
}
int main(int argc, char **argv) {
  long rn, tn; uint8_t *rom = slurp(argv[1], &rn); char *txt = (char *)slurp(argv[2], &tn); int limit = argc > 4 ? atoi(argv[4]) : 1 << 30;
  static uint16_t mask[400000]; int total = 0; char *p = txt;
  while (*p) { char *nl = strchr(p, '\n'); if (nl) *nl = 0; int t0; if (sscanf(p, "# fim quadros=%d", &t0) == 1) total = t0;
    else if (p[0] != '#' && p[0]) { char *q = p; int a = strtol(q, &q, 10), e = strtol(q, &q, 10); uint16_t m = 0; char *s = q;
      for (int b = 0; b < 12; b++) { char *f = strstr(s, BTN[b]); while (f) { int l = strlen(BTN[b]); if ((f == s || f[-1] == ' ') && (f[l] == 0 || f[l] == ' ' || f[l] == '\r')) { m |= 1 << b; break; } f = strstr(f + 1, BTN[b]); } }
      for (int f = a; f < e && f < 400000; f++) mask[f] |= m; }
    if (!nl) break; p = nl + 1; }
  S = snes_init(); if (!snes_loadRom(S, rom, (int)rn)) return 1; out = fopen(argv[3], "w"); g_rd_hook = hook; if (total > limit) total = limit;
  for (int f = 0; f < total; f++) { for (int b = 0; b < 12; b++) snes_setButtonState(S, 1, b, (mask[f] >> b) & 1); snes_runFrame(S);
    const uint8_t *w = S->ram; inb = 0; for (int i = 0; i < 6; i++) { int sl = 4 + i; if ((w[0x3aa0 + 2*sl] & 1) && (w[0x3bf4+2*sl] | w[0x3bf5+2*sl] << 8) > 0) inb = 1; } }
  fclose(out); return 0;
}
