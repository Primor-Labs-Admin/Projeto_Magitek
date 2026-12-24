/* Replays a Bancada input and logs every CPU read of ROM bank $CF offsets $8400-$FFFF (monster AI table/scripts),
   grouped per frame, together with enemy ids present. Needs a LakeSnes copy with a read hook (see docs/gd210/ia_inimigos.md).
   Private output. Use: ai_read_trace ROM trecho.txt OUT.log */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "snes.h"
extern void (*g_rd_hook)(uint32_t, uint8_t);
static const char *BTN[12] = {"B","Y","SELECT","START","UP","DOWN","LEFT","RIGHT","A","X","L","R"};
static uint8_t *slurp(const char *p, long *n) { FILE *f = fopen(p, "rb"); if (!f) { perror(p); exit(1); } fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *b = malloc(*n + 1); fread(b, 1, *n, f); b[*n] = 0; fclose(f); return b; }
static int le(const uint8_t *w, int p) { return w[p] | w[p+1] << 8; }
static FILE *log_; static int cur_f; static uint32_t lastadr = 0xFFFFFFFF; static int inbattle;
static void hook(uint32_t adr, uint8_t v) {
  if (!inbattle) return;
  uint32_t bank = adr >> 16, off = adr & 0xFFFF;
  if ((bank == 0xCF || bank == 0x4F) && off >= 0x8400) {
    if (lastadr != 0xFFFFFFFF && off == (lastadr & 0xFFFF) + 1) { lastadr = adr; fprintf(log_, " %02x", v); }
    else { fprintf(log_, "\n%d @%04x: %02x", cur_f, off, v); lastadr = adr; }
  }
}
int main(int argc, char **argv) {
  if (argc < 4) return 2;
  long rn, tn; uint8_t *rom = slurp(argv[1], &rn); char *txt = (char *)slurp(argv[2], &tn);
  static uint16_t mask[400000]; int total = 0;
  char *p = txt; while (*p) { char *nl = strchr(p, '\n'); if (nl) *nl = 0;
    int t0; if (sscanf(p, "# fim quadros=%d", &t0) == 1) total = t0;
    else if (p[0] != '#' && p[0]) { char *q = p; int a = strtol(q, &q, 10), e = strtol(q, &q, 10); uint16_t m = 0; char *s = q;
      for (int b = 0; b < 12; b++) { char *f = strstr(s, BTN[b]); while (f) { int l = strlen(BTN[b]); if ((f == s || f[-1] == ' ') && (f[l] == 0 || f[l] == ' ' || f[l] == '\r')) { m |= 1 << b; break; } f = strstr(f + 1, BTN[b]); } }
      for (int f = a; f < e && f < 400000; f++) mask[f] |= m; }
    if (!nl) break; p = nl + 1; }
  Snes *s = snes_init(); if (!snes_loadRom(s, rom, (int)rn)) return 1;
  log_ = fopen(argv[3], "w"); g_rd_hook = hook; int lastenemy = -1;
  for (int f = 0; f < total; f++) {
    for (int b = 0; b < 12; b++) snes_setButtonState(s, 1, b, (mask[f] >> b) & 1);
    cur_f = f; lastadr = 0xFFFFFFFF; snes_runFrame(s);
    const uint8_t *w = s->ram; char ids[100] = ""; int any = 0, n = 0;
    for (int i = 0; i < 6; i++) { int sl = 4 + i, pr = w[0x3aa0 + 2*sl] & 1, hp = le(w, 0x3bf4 + 2*sl), id = le(w, 0x2001 + 2*i);
      if (pr && hp > 0 && id < 512) { any = 1; n += snprintf(ids + n, sizeof ids - n, " e%d=%d", i, id); } }
    inbattle = any;
    if (any && f % 30 == 0) fprintf(log_, "\n%d ENEMIES%s", f, ids);
  }
  fclose(log_); return 0;
}
