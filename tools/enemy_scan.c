/* Replays a Bancada input file natively and logs which enemies were in battle (ids from battle RAM).
   Output (text, private use): one line per sample where >=1 enemy present, plus screen/VRAM/OAM dumps shortly after
   each new enemy id first appears. Build: cc -O2 -std=gnu99 -w -Ioracle/lakesnes tools/enemy_scan.c oracle/lakesnes/*.c -lm -o /tmp/sp/enemy_scan
   Use: enemy_scan ROM trecho.txt OUTDIR */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "snes.h"
#include "ppu.h"
static const char *BTN[12] = {"B","Y","SELECT","START","UP","DOWN","LEFT","RIGHT","A","X","L","R"};
static uint8_t *slurp(const char *p, long *n) { FILE *f = fopen(p, "rb"); if (!f) { perror(p); exit(1); } fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *b = malloc(*n + 1); fread(b, 1, *n, f); b[*n] = 0; fclose(f); return b; }
static void dump(const char *dir, const char *name, const void *d, size_t n) { char p[512]; snprintf(p, sizeof p, "%s/%s", dir, name); FILE *f = fopen(p, "wb"); fwrite(d, 1, n, f); fclose(f); }
static int le(const uint8_t *w, int p) { return w[p] | w[p+1] << 8; }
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
  static uint8_t px[512 * 480 * 4]; int seen[1024] = {0}, pend[64][2], np = 0; char path[600];
  snprintf(path, sizeof path, "%s/inimigos.log", argv[3]); FILE *log = fopen(path, "w");
  for (int f = 0; f < total; f++) {
    for (int b = 0; b < 12; b++) snes_setButtonState(s, 1, b, (mask[f] >> b) & 1);
    snes_runFrame(s);
    for (int i = 0; i < np; i++) if (pend[i][0] == f) {
      char nm[64]; snes_setPixels(s, px);
      snprintf(nm, sizeof nm, "e%d_vram.bin", pend[i][1]); dump(argv[3], nm, s->ppu->vram, sizeof s->ppu->vram);
      snprintf(nm, sizeof nm, "e%d_cgram.bin", pend[i][1]); dump(argv[3], nm, s->ppu->cgram, sizeof s->ppu->cgram);
      snprintf(nm, sizeof nm, "e%d_oam.bin", pend[i][1]); dump(argv[3], nm, s->ppu->oam, sizeof s->ppu->oam);
      snprintf(nm, sizeof nm, "e%d_screen.bgra", pend[i][1]); dump(argv[3], nm, px, sizeof px); }
    if (f % 10 == 9) {
      const uint8_t *w = s->ram; int any = 0; char buf[400]; int n = snprintf(buf, sizeof buf, "%d map=%d form=%d:", f, le(w, 0x82) & 0x3ff, le(w, 0x11e0));
      for (int i = 0; i < 6; i++) { int sl = 4 + i, pr = w[0x3aa0 + 2*sl] & 1, hp = le(w, 0x3bf4 + 2*sl), mhp = le(w, 0x3c1c + 2*sl), id = le(w, 0x2001 + 2*i);
        if (pr && hp > 0 && mhp > 0 && id < 512) { any = 1; n += snprintf(buf + n, sizeof buf - n, " [%d id=%d hp=%d/%d]", i, id, hp, mhp);
          if (!seen[id] && np < 64) { seen[id] = 1; pend[np][0] = f + 90; pend[np][1] = id; np++; } } }
      if (any) fprintf(log, "%s\n", buf); }
  }
  fclose(log); return 0;
}
