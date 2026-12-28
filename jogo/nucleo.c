#include "nucleo.h"
#include "motor_c.h"
#include <stdlib.h>
#include <string.h>

Snes* nucleo_cria(const uint8_t* rom, size_t n) {
  Snes* s = snes_init();
  if (s && !snes_loadRom(s, rom, (int)n)) { snes_free(s); s = NULL; }
  return s;
}

int nucleo_quadro(Snes* s, uint32_t botoes) {
  for (int b = 0; b < 12; b++) snes_setButtonState(s, 1, b, (botoes >> b) & 1);
  nucleo_brilho = 0;
  nucleo_prepara_ppu(s);
  if (motor_c_dono(s)) motor_c_quadro(s, botoes); else snes_runFrame(s); /* sem motor: so nas ferramentas de conferencia */
  return nucleo_brilho;
}

void nucleo_imagem(Snes* s, uint32_t* argb) {
  static uint8_t px[512 * 480 * 4];
  snes_setPixels(s, px);
  for (int y = 0; y < TELA_A; y++) {
    const uint8_t* o = &px[(16 + y * 2) * 512 * 4];
    for (int x = 0; x < TELA_L; x++, o += 8)
      *argb++ = 0xff000000u | (uint32_t)o[2] << 16 | (uint32_t)o[1] << 8 | o[0];
  }
}

/* O estado do LakeSnes guarda se a ROM esta no modo rapido ($420D), mas nao refaz a tabela de tempos de acesso, que e
 * do processo. Num nucleo recem-ligado o jogo continuaria com os tempos do modo lento e a partida iria se afastando da
 * original. Trocar o valor e escrever o registrador de novo refaz a tabela. */
bool nucleo_carrega_estado(Snes* s, uint8_t* d, int n) {
  if (!snes_loadState(s, d, n)) return false;
  bool rapido = s->fastMem, atraso = s->cpu->intDelay;
  uint8_t barramento = s->openBus;
  s->fastMem = !rapido;
  snes_write(s, 0x420d, rapido);
  s->openBus = barramento;
  s->cpu->intDelay = atraso;
  return true;
}

uint8_t* nucleo_salva_estado(Snes* s, int* n) {
  if (motor_c_dono(s)) return motor_c_guarda(s, n);
  *n = snes_saveState(s, NULL);
  uint8_t* d = malloc((size_t)*n);
  if (d) snes_saveState(s, d);
  return d;
}

uint32_t crc32_de(const uint8_t* d, size_t n) {
  uint32_t c = ~0u;
  while (n--) {
    c ^= *d++;
    for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xedb88320u & (0u - (c & 1)));
  }
  return ~c;
}
