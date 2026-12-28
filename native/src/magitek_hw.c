#include <stddef.h>
#include "magitek_hw.h"

static struct { MgHwOut out; void *user; uint8_t *sram; uint32_t at; } hw;
static struct { MgHwWait wait; void *user; uint16_t pad[2]; } turn;
static struct { MgHwWait wait; void *user; } line, picture;
static struct { MgHwPort read; void *user; } reader;
static uint8_t sound_ports[4], interrupts, resting;
static uint8_t no_sram[MG_HW_SRAM_SIZE];

void mg_hw_set_hook(MgHwOut out, void *user){ hw.out = out; hw.user = user; }
void mg_hw_set_sram(uint8_t *sram){ hw.sram = sram; }
uint8_t *mg_hw_sram(void){ return hw.sram ? hw.sram : no_sram; }
void mg_hw_out(uint16_t reg, uint8_t value){
    if(reg == 0x4200) interrupts = value;
    if(hw.out) hw.out(hw.user, reg, value);
}
void mg_hw_rest(unsigned place){ resting = (uint8_t)place; }
unsigned mg_hw_resting(void){ return resting; }
void mg_hw_set_interrupts(uint8_t value){ interrupts = value; }
uint8_t mg_hw_interrupts(void){ return interrupts; }
void mg_hw_out16(uint16_t reg, unsigned value){
    mg_hw_out(reg, (uint8_t)value);
    mg_hw_out((uint16_t)(reg + 1), (uint8_t)(value >> 8));
}
void mg_hw_out_twice(uint16_t reg, unsigned value){
    mg_hw_out(reg, (uint8_t)value);
    mg_hw_out(reg, (uint8_t)(value >> 8));
}
void mg_hw_wram_seek(uint32_t at){ hw.at = at & 0x1ffffu; }
uint32_t mg_hw_wram_tell(void){ return hw.at; }
void mg_hw_wram_put(uint8_t *w, uint8_t value){ w[hw.at] = value; hw.at = (hw.at + 1) & 0x1ffffu; }
void mg_hw_set_pads(uint16_t first, uint16_t second){ turn.pad[0] = first; turn.pad[1] = second; }
uint16_t mg_hw_pad(unsigned which){ return turn.pad[which & 1]; }
void mg_hw_set_wait(MgHwWait wait, void *user){ turn.wait = wait; turn.user = user; }
void mg_hw_set_wait_line(MgHwWait wait, void *user){ line.wait = wait; line.user = user; }
void mg_hw_set_wait_picture(MgHwWait wait, void *user){ picture.wait = wait; picture.user = user; }
void mg_hw_wait_picture(void){ if(picture.wait) picture.wait(picture.user); }
void mg_hw_wait_line(void){ if(line.wait) line.wait(line.user); }
void mg_hw_wait(void){ if(turn.wait) turn.wait(turn.user); }
void mg_hw_set_sound_ports(const uint8_t *four){ unsigned i; for(i = 0; i < 4; i++) sound_ports[i] = four[i]; }
uint8_t mg_hw_sound_port(unsigned which){ return reader.read ? reader.read(reader.user, which & 3) : sound_ports[which & 3]; }
void mg_hw_set_sound_reader(MgHwPort read, void *user){ reader.read = read; reader.user = user; }
int mg_hw_sound_live(void){ return reader.read != NULL; }
