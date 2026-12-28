/* SPDX-License-Identifier: GPL-3.0-only -- feito com a desmontagem everything8215/ff6: ver THIRD_PARTY_NOTICES.md */
#include "magitek.h"

int magitek_inventory_count(const MagitekState *st, uint8_t item_id) {
    if (!st || item_id == 0xff) return 0;
    int total = 0;
    for (unsigned i = 0; i < 256; ++i) if (st->wram[WRAM_ITEM_IDS+i] == item_id) total += st->wram[WRAM_ITEM_QTYS+i];
    return total;
}
/* GiveItem: search existing item before empty slot, cap at 99.
 * Bulk quantity is a native API convenience. Invalid sentinel/overflow rejected. */
int magitek_inventory_add(MagitekState *st, uint8_t item_id, uint8_t qty) {
    if (!st || item_id == 0xff || qty == 0) return -1;
    for (unsigned i=0;i<256;++i) if(st->wram[WRAM_ITEM_IDS+i]==item_id) {
        unsigned n=(unsigned)st->wram[WRAM_ITEM_QTYS+i]+qty;
        st->wram[WRAM_ITEM_QTYS+i]=(uint8_t)(n>99?99:n); return 0;
    }
    for(unsigned i=0;i<256;++i) if(st->wram[WRAM_ITEM_IDS+i]==0xff) {
        st->wram[WRAM_ITEM_IDS+i]=item_id; st->wram[WRAM_ITEM_QTYS+i]=(qty>99?99:qty); return 0;
    }
    return -1;
}
/* EventCmd_81: first matching item, decrement once, free slot at zero. */
int magitek_inventory_take(MagitekState *st, uint8_t item_id) {
    if (!st || item_id==0xff) return -1;
    for(unsigned i=0;i<256;++i) if(st->wram[WRAM_ITEM_IDS+i]==item_id) {
        uint8_t *q=&st->wram[WRAM_ITEM_QTYS+i];
        if (!*q) return -1; /* invalid imported slot, do not underflow */
        if (!--*q) st->wram[WRAM_ITEM_IDS+i]=0xff;
        return 1;
    }
    return 0;
}
static void set_gil(MagitekState *st,uint32_t v) {
    st->wram[WRAM_GIL_LO]=(uint8_t)v; st->wram[WRAM_GIL_LO+1]=(uint8_t)(v>>8); st->wram[WRAM_GIL_LO+2]=(uint8_t)(v>>16);
}
/* EventCmd_84: preserve original wordwise cap comparison, including its edge quirk. */
int magitek_give_gil(MagitekState *st,uint16_t amount) {
    if(!st) return -1;
    uint32_t v=(magitek_get_gil(st)+amount)&0xffffffu;
    if ((v>>16)>=(9999999u>>16) && (v&0xffffu)>=(9999999u&0xffffu)) v=9999999u;
    set_gil(st,v); return 0;
}
int magitek_take_gil(MagitekState *st,uint16_t amount) {
    if(!st) return -1;
    uint32_t v=magitek_get_gil(st);
    st->wram[0x1eb7u]&=(uint8_t)~0x40u;
    if(v<amount){st->wram[0x1eb7u]|=0x40u;return 0;}
    set_gil(st,v-amount);return 1;
}
