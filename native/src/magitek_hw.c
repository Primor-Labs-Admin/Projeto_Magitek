#include <stddef.h>
#include "magitek_hw.h"

static MgHwState now;
static uint8_t no_sram[MG_HW_SRAM_SIZE];

void mg_hw_set_hook(MgHwOut out, void *user){ now.out = out; now.user = user; }
void mg_hw_set_sram(uint8_t *sram){ now.sram = sram; }
uint8_t *mg_hw_sram(void){ return now.sram ? now.sram : no_sram; }
void mg_hw_out(uint16_t reg, uint8_t value){
    if(reg == 0x4200) now.interrupts = value;
    if(now.out) now.out(now.user, reg, value);
}
void mg_hw_rest(unsigned place){ now.resting = (uint8_t)place; }
unsigned mg_hw_resting(void){ return now.resting; }
void mg_hw_set_interrupts(uint8_t value){ now.interrupts = value; }
uint8_t mg_hw_interrupts(void){ return now.interrupts; }
void mg_hw_out16(uint16_t reg, unsigned value){
    mg_hw_out(reg, (uint8_t)value);
    mg_hw_out((uint16_t)(reg + 1), (uint8_t)(value >> 8));
}
void mg_hw_out_twice(uint16_t reg, unsigned value){
    mg_hw_out(reg, (uint8_t)value);
    mg_hw_out(reg, (uint8_t)(value >> 8));
}
void mg_hw_wram_seek(uint32_t at){ now.at = at & 0x1ffffu; }
uint32_t mg_hw_wram_tell(void){ return now.at; }
void mg_hw_wram_put(uint8_t *w, uint8_t value){ w[now.at] = value; now.at = (now.at + 1) & 0x1ffffu; }
void mg_hw_set_pads(uint16_t first, uint16_t second){ now.pad[0] = first; now.pad[1] = second; }
uint16_t mg_hw_pad(unsigned which){ return now.pad[which & 1]; }
void mg_hw_set_wait(MgHwWait wait, void *user){ now.frame_wait = wait; now.frame_user = user; }
void mg_hw_set_wait_line(MgHwWait wait, void *user){ now.line_wait = wait; now.line_user = user; }
void mg_hw_set_wait_picture(MgHwWait wait, void *user){ now.picture_wait = wait; now.picture_user = user; }
void mg_hw_wait_picture(void){ if(now.picture_wait) now.picture_wait(now.picture_user); }
void mg_hw_wait_line(void){ if(now.line_wait) now.line_wait(now.line_user); }
void mg_hw_wait(void){ if(now.frame_wait) now.frame_wait(now.frame_user); }
void mg_hw_set_wait_late(MgHwWait wait, void *user){ now.late_wait = wait; now.late_user = user; }
void mg_hw_wait_late(void){ if(now.late_wait) now.late_wait(now.late_user); else mg_hw_wait(); }
void mg_hw_set_sound_ports(const uint8_t *four){ unsigned i; for(i = 0; i < 4; i++) now.sound_ports[i] = four[i]; }
uint8_t mg_hw_sound_port(unsigned which){ return now.reader_read ? now.reader_read(now.reader_user, which & 3) : now.sound_ports[which & 3]; }
void mg_hw_set_sound_reader(MgHwPort read, void *user){ now.reader_read = read; now.reader_user = user; }
int mg_hw_sound_live(void){ return now.reader_read != NULL; }
void mg_hw_keep(MgHwState *state){ *state = now; }
void mg_hw_put(const MgHwState *state){ now = *state; }
