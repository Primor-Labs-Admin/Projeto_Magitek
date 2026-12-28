/* Confere o video e o chip de som do programa (jogo/video.c e jogo/chip_som.c) com os do LakeSnes, sem ROM: memorias e
 * registradores sorteados, comparando cada ponto da imagem e cada amostra. confere_maquina [CASOS] [SEMENTE]
 * So sorteia o que o jogo usa: modos 1, 2 e 7, sem $2133 e sem cores diretas; no modo 2, sem mosaico e so com colunas que
 * sobem e descem (a primeira coluna fica de fora: o console nao a inclina, e nos continuamos a reta).
 * Montar: make -C jogo build/confere_maquina */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "snes.h"
#include "../../jogo/chip_som.h"
#include "../../jogo/video.h"

static uint32_t semente = 1;
static unsigned sorte(void) { semente ^= semente << 13; semente ^= semente >> 17; semente ^= semente << 5; return semente >> 3; }
static Video v;
static ChipSom c;

static void registra(Snes* s, uint8_t reg, unsigned x) { ppu_write(s->ppu, reg, (uint8_t)x); video_escreve(&v, reg, (uint8_t)x, s->vPos, false); }

static long imagem(Snes* s, unsigned caso) {
  static const uint8_t modos[4] = { 1, 1, 2, 7 };
  static uint8_t px[512 * 480 * 4];
  uint32_t linha[TELA_L];
  long erros = 0;
  int modo = modos[caso % 4];
  snes_reset(s, true);
  video_liga(&v);
  registra(s, 0x15, 0x80);
  for (int i = 0; i < 0x8000; i++) { unsigned x = sorte(), y = sorte() & 7 ? 0xffff : 0; if (i % 256 == 0) registra(s, 0x16, i & 255), registra(s, 0x17, i >> 8); x &= y; registra(s, 0x18, x); registra(s, 0x19, x >> 8); }
  registra(s, 0x21, 0);
  for (int i = 0; i < 512; i++) registra(s, 0x22, i & 1 ? sorte() & 127 : sorte());
  registra(s, 0x02, 0); registra(s, 0x03, 0);
  for (int i = 0; i < 544; i++) registra(s, 0x04, sorte());
  for (int k = 0; k < 4; k++) registra(s, (uint8_t)(0x07 + k), sorte());
  for (int k = 0; k < 2; k++) registra(s, (uint8_t)(0x0b + k), sorte());
  if (modo == 2) for (int i = 0; i < 0x800; i++) { int a = (s->ppu->bgLayer[2].tilemapAdr + i) & 0x7fff; if (!(i >> 5 & 1)) { registra(s, 0x16, a & 255); registra(s, 0x17, a >> 8); registra(s, 0x18, 0); registra(s, 0x19, 0); } }
  for (int l = 1; l <= TELA_A; l++) {
    s->vPos = (uint16_t)l;
    if (l == 1 || sorte() % 6 == 0) {
      registra(s, 0x00, sorte() % 16 ? sorte() & 15 : 0x80);
      registra(s, 0x01, sorte());
      registra(s, 0x05, (modo == 2 ? 0 : sorte() & 0xf8) | modo);
      registra(s, 0x06, modo == 2 || sorte() & 1 ? 0 : sorte());
      for (uint8_t r = 0x0d; r <= 0x14; r++) if (modo != 2 || r < 0x11) { registra(s, r, sorte()); registra(s, r, sorte()); }
      registra(s, 0x1a, sorte());
      for (uint8_t r = 0x1b; r <= 0x20; r++) { registra(s, r, sorte()); registra(s, r, sorte() & 1 ? 0 : sorte()); }
      for (uint8_t r = 0x23; r <= 0x2f; r++) registra(s, r, sorte());
      registra(s, 0x30, sorte() & 0xfe); registra(s, 0x31, sorte()); registra(s, 0x32, sorte());
      registra(s, 0x03, sorte() & 0x80); registra(s, 0x02, sorte());
    }
    ppu_runLine(s->ppu, l);
    video_linha(&v, l, linha, NULL);
    memcpy(px + (l - 1) * TELA_L * 4, linha, sizeof linha);
  }
  static uint8_t certo[512 * 480 * 4];
  snes_setPixels(s, certo);
  for (int y = 0; y < TELA_A; y++) for (int x = modo == 2 ? 8 : 0; x < (modo == 2 ? 248 : TELA_L); x++) {
    const uint8_t *o = &certo[((16 + y * 2) * 512 + 2 * x) * 4], *n = px + (y * TELA_L + x) * 4;
    if (memcmp(o, n, 3) && erros++ < 20) printf("imagem, caso %u, modo %d: linha %d, coluna %d\n", caso, modo, y + 1, x);
  }
  return erros;
}

static long som(Snes* s, unsigned caso) {
  long erros = 0;
  snes_reset(s, true);
  chip_liga(&c);
  for (int i = 0; i < 0x10000; i++) c.ram[i] = s->apu->ram[i] = (uint8_t)sorte();
  /* blocos que quase sempre continuam, para as vozes nao pararem logo */
  for (int i = 0; i < 0x10000; i++) if (sorte() % 4) c.ram[i] = s->apu->ram[i] &= 0xfe;
  for (int passo = 0; passo < 4000; passo++) {
    for (int k = sorte() % 4; k; k--) {
      unsigned qual = sorte() & 127, x = sorte();
      if (qual == 0x6c && sorte() % 8) x &= 0x3f;
      if (qual == 0x5c && sorte() % 4) x = 0;
      if (qual == 0x7d) x &= 1;
      dsp_write(s->apu->dsp, (uint8_t)qual, (uint8_t)x);
      chip_escreve(&c, 0xf2, (uint8_t)qual); chip_escreve(&c, 0xf3, (uint8_t)x);
      s->apu->ram[0xf2] = c.ram[0xf2]; s->apu->ram[0xf3] = c.ram[0xf3];
    }
    for (int k = 0; k < 8; k++) { dsp_cycle(s->apu->dsp); chip_anda(&c, 32); }
    const Dsp* d = s->apu->dsp;
    if (d->sampleOutL != c.mistura[0] || d->sampleOutR != c.mistura[1] || memcmp(d->ram, c.reg, 128) || (passo % 256 == 0 && memcmp(s->apu->ram, c.ram, 0x10000))) {
      printf("som, caso %u: passo %d\n", caso, passo);
      return ++erros;
    }
  }
  return erros;
}

int main(int n, char** a) {
  unsigned casos = n > 1 ? (unsigned)atoi(a[1]) : 100;
  long i = 0, o = 0;
  if (n > 2) semente = (uint32_t)atoi(a[2]) | 1;
  Snes* s = snes_init();
  static uint8_t rom[0x10000];
  s->ramFill = 0;
  if (!s || !snes_loadRom(s, rom, sizeof rom)) return 1;
  for (unsigned k = 0; k < casos; k++) { i += imagem(s, k); o += som(s, k) != 0; }
  printf("%u casos: %ld pontos de imagem diferentes, %ld casos de som diferentes\n", casos, i, o);
  return i || o;
}
