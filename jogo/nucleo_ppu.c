/* O PPU do LakeSnes sem nenhuma mudanca no arquivo original: ele e incluido aqui para que a interface possa
 * (1) saber que camada venceu em cada pixel e (2) ter duas instancias no mesmo processo. A segunda precisa disto porque
 * o brilho atual e uma variavel unica do arquivo (bright_now), e nao da instancia. */
#include <stdbool.h>
#define ppu_runLine ppu_runLine_original
#include "../oracle/lakesnes/ppu.c"
#undef ppu_runLine
#include "nucleo.h"

uint8_t nucleo_camada[TELA_A][TELA_L];
bool nucleo_quer_camada;
int nucleo_brilho; /* o jogo de campo apaga a tela no fim de cada quadro, entao so vale o que as linhas mostraram */

void ppu_runLine(Ppu* ppu, int linha) {
  bright_now = bright_lut[ppu->brightness & 15];
  ppu_runLine_original(ppu, linha);
  if (!ppu->forcedBlank && ppu->brightness > nucleo_brilho) nucleo_brilho = ppu->brightness;
  if (!nucleo_quer_camada || linha < 1 || linha > TELA_A) return;
  uint8_t* saida = nucleo_camada[linha - 1];
  if (ppu->forcedBlank) { memset(saida, 5, TELA_L); return; }
  layerCache[0] = layerCache[1] = layerCache[2] = layerCache[3] = -1;
  for (int x = 0; x < TELA_L; x++) {
    int r, g, b;
    for (int k = 0; k < 6; k++) bg_window_state[k] = ppu_getWindowState(ppu, k, x);
    saida[x] = (uint8_t)ppu_getPixel(ppu, x, linha, false, &r, &g, &b);
  }
}
