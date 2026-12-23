/* Nucleo WebAssembly da Bancada FF6 (Magitek): LakeSnes original (oracle/lakesnes) com o minimo para a pagina:
 * carregar ROM e save, botoes, quadro, imagem, WRAM, save do cartucho (.srm) e estados instantaneos.
 * A pagina nunca recebe a ROM de volta: so o que o proprio jogador pediu (save, estado). */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "cart.h"
#include "snes.h"

static Snes* g;
static uint8_t px[512 * 480 * 4];
static uint8_t rgba[256 * 224 * 4];
static uint8_t* dump;           /* buffer reutilizado por save/estado */
static uint32_t dumpCap;

void* bench_alloc(uint32_t n) { return malloc(n); }

static uint8_t* dumpBuf(uint32_t n) {
  if (n > dumpCap) { free(dump); dump = malloc(n); dumpCap = dump ? n : 0; }
  return dump;
}

int bench_load_rom(uint8_t* data, uint32_t len) {
  if (g) { snes_free(g); g = NULL; }
  g = snes_init();
  int ok = g && snes_loadRom(g, data, (int)len) ? 1 : 0;
  free(data);
  return ok;
}
int bench_load_sram(uint8_t* data, uint32_t len) {
  int ok = g && snes_loadBattery(g, data, (int)len) ? 1 : 0;
  free(data);
  return ok;
}
void bench_reset(void) { if (g) snes_reset(g, true); }
void bench_set_buttons(uint32_t mask) { for (int b = 0; b < 12; b++) snes_setButtonState(g, 1, b, (mask >> b) & 1); }
void bench_run_frame(void) { snes_runFrame(g); }

uint8_t* bench_pixels(void) {
  snes_setPixels(g, px);
  for (int y = 0; y < 224; y++) {
    const uint8_t* s = &px[((16 + y * 2) * 512) * 4];
    uint8_t* d = &rgba[y * 256 * 4];
    for (int x = 0; x < 256; x++, s += 8, d += 4) { d[0] = s[2]; d[1] = s[1]; d[2] = s[0]; d[3] = 255; }
  }
  return rgba;
}
uint8_t* bench_wram(void) { return g->ram; }

/* save do cartucho (o mesmo conteudo de um .srm, 8192 bytes no FF6) */
int bench_sram_size(void) { return g ? snes_saveBattery(g, NULL) : 0; }
uint8_t* bench_sram_dump(void) {
  int n = bench_sram_size();
  if (n <= 0) return NULL;
  uint8_t* b = dumpBuf((uint32_t)n);
  if (b) snes_saveBattery(g, b);
  return b;
}

/* estado instantaneo (o formato do LakeSnes; o mesmo do oraculo do Magitek) */
int bench_state_size(void) { return g ? snes_saveState(g, NULL) : 0; }
uint8_t* bench_state_dump(void) {
  int n = bench_state_size();
  if (n <= 0) return NULL;
  uint8_t* b = dumpBuf((uint32_t)n);
  if (b) snes_saveState(g, b);
  return b;
}
int bench_state_load(uint8_t* data, uint32_t len) {
  int ok = g && snes_loadState(g, data, (int)len) ? 1 : 0;
  free(data);
  return ok;
}
