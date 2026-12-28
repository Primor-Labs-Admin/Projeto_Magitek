/* Registro de uso da ROM (Magitek, tools/rommap). Desligado por padrao; so observa. */
#include <stdint.h>
enum { REG_NADA = 0, REG_OPC = 1, REG_OPD = 2, REG_DADO = 4, REG_VRAM = 8, REG_CGRAM = 16, REG_OAM = 32, REG_WRAM = 64, REG_HDMA = 128,
  REG_M0 = 256, REG_M1 = 512, REG_X0 = 1024, REG_X1 = 2048 };
#define REG_ROM 0x300000
#define REG_PARES (1 << 21)
extern int reg_on, reg_tipo, reg_mx, reg_hd;
extern uint32_t reg_pc;
extern uint16_t reg_uso[REG_ROM];
extern uint32_t reg_quem[REG_ROM];              /* primeiro PC que leu o byte como dado (ou disparou o DMA) */
extern uint64_t reg_par[REG_PARES];             /* pares distintos (PC leitor, pagina de 256 bytes lida), +1 */
extern uint8_t reg_ram[0x20000], reg_aram[0x10000]; /* opcode executado na WRAM / na RAM do som */
extern uint32_t reg_npar;
/* endereco da CPU -> deslocamento na ROM HiROM de 3 MB, ou -1 */
static inline int reg_off(uint32_t a) {
  uint32_t b = (a >> 16) & 0x7f; a &= 0xffff;
  if (((b & 0x3f) == 0x3e || (b & 0x3f) == 0x3f) && b >= 0x7e) return -1;
  if (b < 0x40 && a < 0x8000) return -1;
  uint32_t o = ((b & 0x3f) << 16) | a;
  return o < REG_ROM ? (int)o : -1;
}
static inline void reg_leitor(int o) {
  if (!reg_quem[o]) reg_quem[o] = reg_pc | 0x1000000;
  uint64_t k = (((uint64_t)reg_pc << 14) | (o >> 8)) + 1;
  uint32_t h = (uint32_t)((k * 0x9E3779B97F4A7C15ull) >> 43);
  while (reg_par[h] != k) {
    if (!reg_par[h]) { if (reg_npar < REG_PARES / 2) { reg_par[h] = k; reg_npar++; } return; }
    h = (h + 1) & (REG_PARES - 1);
  }
}
static inline void reg_cpu(uint32_t adr, int t) {
  if (t == REG_NADA) return;
  int o = reg_off(adr);
  if (o < 0) {
    if (t == REG_OPC) { uint32_t b = adr >> 16; if (b == 0x7e || b == 0x7f) reg_ram[adr & 0x1ffff] = 1; else if ((b & 0x7f) < 0x40 && (adr & 0xffff) < 0x2000) reg_ram[adr & 0x1fff] = 1; }
    return;
  }
  reg_uso[o] |= t == REG_OPC ? (t | reg_mx) : t;
  if (t == REG_DADO) reg_leitor(o);
}
static inline void reg_dma(uint32_t adr, int t) {
  int hd = reg_hd || t == REG_HDMA; reg_hd = 0; if (hd) t = REG_HDMA; /* HDMA corre no meio de qualquer rotina: nao ha 'quem leu' */
  if (!reg_on) return;
  if (((adr >> 16) & 0xff) == 0x7e || ((adr >> 16) & 0xff) == 0x7f) return;
  int o = reg_off(adr);
  if (o >= 0) { reg_uso[o] |= t; if (!hd) reg_leitor(o); }
}
#ifdef REG_AQUI
int reg_on = 0, reg_tipo = REG_DADO, reg_mx = 0, reg_hd = 0;
uint32_t reg_pc = 0, reg_npar = 0;
uint16_t reg_uso[REG_ROM];
uint32_t reg_quem[REG_ROM];
uint64_t reg_par[REG_PARES];
uint8_t reg_ram[0x20000], reg_aram[0x10000];
void reg_ligado(int v) { reg_on = v; reg_tipo = REG_DADO; }
void reg_zera(void) { for (int i = 0; i < REG_ROM; i++) reg_uso[i] = 0, reg_quem[i] = 0; for (int i = 0; i < REG_PARES; i++) reg_par[i] = 0; for (int i = 0; i < 0x20000; i++) reg_ram[i] = 0; for (int i = 0; i < 0x10000; i++) reg_aram[i] = 0; reg_npar = 0; }
void* reg_p(int k) { return k == 0 ? (void*)reg_uso : k == 1 ? (void*)reg_quem : k == 2 ? (void*)reg_par : k == 3 ? (void*)reg_ram : (void*)reg_aram; }
#endif
