/* Replays a Bancada input file natively and dumps PPU state (VRAM, CGRAM, OAM, screen) at chosen frames.
   Private use only: the output contains game graphics and must never be committed.
   Build: cc -O2 -std=gnu99 -Ioracle/lakesnes tools/ppu_dump.c oracle/lakesnes/*.c -lm -o /tmp/sp/ppu_dump
   Use:   ppu_dump ROM trecho.txt OUTDIR frame [frame...] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "snes.h"
#include "ppu.h"
static const char *BTN[12] = {"B","Y","SELECT","START","UP","DOWN","LEFT","RIGHT","A","X","L","R"};
static uint8_t *slurp(const char *p, long *n) { FILE *f = fopen(p, "rb"); if (!f) { perror(p); exit(1); } fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *b = malloc(*n + 1); fread(b, 1, *n, f); b[*n] = 0; fclose(f); return b; }
static void dump(const char *dir, const char *name, const void *d, size_t n) { char p[512]; snprintf(p, sizeof p, "%s/%s", dir, name); FILE *f = fopen(p, "wb"); fwrite(d, 1, n, f); fclose(f); }
int main(int argc, char **argv) {
  if (argc < 5) return 2;
  long rn, tn; uint8_t *rom = slurp(argv[1], &rn); char *txt = (char *)slurp(argv[2], &tn);
  int total = 0; static uint16_t mask[400000]; 
  for (char *l = strtok(txt, "\n"); l; l = strtok(NULL, "\n")) {
    int a, e; if (sscanf(l, "# fim quadros=%d", &total) == 1) continue;
    if (l[0] == '#' || !l[0]) continue;
    char *q = l; a = strtol(q, &q, 10); e = strtol(q, &q, 10); uint16_t m = 0;
    for (char *t = strtok_r(q, " \r", &q); t; t = strtok_r(NULL, " \r", &q)) for (int b = 0; b < 12; b++) if (!strcmp(t, BTN[b])) m |= 1 << b;
    /* strtok_r nesting: re-seed outer strtok not possible, so parse lines manually below */
    (void)m; (void)a; (void)e; break;
  }
  /* manual line parse (strtok above was only to find the header) */
  free(txt); txt = (char *)slurp(argv[2], &tn);
  char *p = txt; while (*p) { char *nl = strchr(p, '\n'); if (nl) *nl = 0;
    int t0; if (sscanf(p, "# fim quadros=%d", &t0) == 1) total = t0;
    else if (p[0] != '#' && p[0]) { char *q = p; int a = strtol(q, &q, 10), e = strtol(q, &q, 10); uint16_t m = 0; char *s = q;
      for (int b = 0; b < 12; b++) { char *f = strstr(s, BTN[b]); while (f) { int okl = (f == s || f[-1] == ' '), okr = (f[strlen(BTN[b])] == 0 || f[strlen(BTN[b])] == ' ' || f[strlen(BTN[b])] == '\r'); if (okl && okr) { m |= 1 << b; break; } f = strstr(f + 1, BTN[b]); } }
      for (int f = a; f < e && f < 400000; f++) mask[f] |= m; }
    if (!nl) break; p = nl + 1; }
  Snes *s = snes_init(); if (!snes_loadRom(s, rom, (int)rn)) { fprintf(stderr, "ROM recusada\n"); return 1; }
  static uint8_t px[512 * 480 * 4]; int ai = 4;
  for (int f = 0; f < total && ai < argc; f++) {
    for (int b = 0; b < 12; b++) snes_setButtonState(s, 1, b, (mask[f] >> b) & 1);
    snes_runFrame(s);
    if (f == atoi(argv[ai])) {
      char nm[64]; snes_setPixels(s, px);
      snprintf(nm, sizeof nm, "f%d_vram.bin", f); dump(argv[3], nm, s->ppu->vram, sizeof s->ppu->vram);
      snprintf(nm, sizeof nm, "f%d_cgram.bin", f); dump(argv[3], nm, s->ppu->cgram, sizeof s->ppu->cgram);
      snprintf(nm, sizeof nm, "f%d_oam.bin", f); dump(argv[3], nm, s->ppu->oam, sizeof s->ppu->oam);
      uint8_t reg[8] = {s->ppu->objSize, s->ppu->objTileAdr1 & 255, s->ppu->objTileAdr1 >> 8, s->ppu->objTileAdr2 & 255, s->ppu->objTileAdr2 >> 8, 0, 0, 0};
      snprintf(nm, sizeof nm, "f%d_obj.bin", f); dump(argv[3], nm, reg, 8);
      snprintf(nm, sizeof nm, "f%d_screen.bgra", f); dump(argv[3], nm, px, sizeof px);
      printf("dump quadro %d\n", f); ai++; }
  }
  return 0;
}
