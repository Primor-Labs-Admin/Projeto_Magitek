/* SPDX-License-Identifier: GPL-3.0-only -- feito com a desmontagem everything8215/ff6: ver THIRD_PARTY_NOTICES.md */
#include "magitek.h"
#include <string.h>

/* Partial data initialization from field/reset.asm and field/init.asm.
 * Boot/title state transitions below remain a scaffold, not original execution. */
uint32_t magitek_abi_version(void) { return 4u; }
size_t magitek_state_size(void) { return sizeof(MagitekState); }
int magitek_set_context(MagitekState *st, int mode, uint32_t frame_count, uint16_t joypad) {
    if (!st || mode < MG_MODE_BOOT || mode > MG_MODE_BATTLE || (joypad & 0xf000u)) return -1;
    st->mode = (MagitekMode)mode;
    st->frame_count = frame_count;
    st->joypad = st->prev_joypad = joypad;
    return 0;
}
void magitek_reset(MagitekState *st) {
    if (!st) return;
    memset(st, 0, sizeof(*st));
    /* $00 = 0x0000, $02 = 0xFFFF (reset.asm lines 33-36) */
    st->wram[WRAM_CONST_ZERO] = 0x00;
    st->wram[WRAM_CONST_ZERO + 1] = 0x00;
    st->wram[WRAM_CONST_FFFF] = 0xFF;
    st->wram[WRAM_CONST_FFFF + 1] = 0xFF;
    /* StartingMapIndex / FieldMain flags (reset.asm lines 40-57) */
    st->wram[WRAM_FIELD_FADE] = 0x00;
    st->wram[WRAM_MAP_LOAD_EN] = 0x01;
    st->wram[0x11FAu] = 0x40;
    st->wram[WRAM_MAP_ID_LO] = 3;
    st->wram[WRAM_START_X] = st->wram[WRAM_START_Y] = 8;
    memset(&st->wram[WRAM_ITEM_IDS], 0xFF, 256);
    for (unsigned i = 0; i < 16; ++i) {
        st->wram[0x1600u + 37u * i] = 0xff;
        st->wram[0x161eu + 37u * i] = 0xff;
    }
    memset(&st->wram[0x1ff3u], 1, 4);
    st->wram[0x1d55u] = 0xff;
    st->wram[0x1d56u] = 0x7f;
    st->mode = MG_MODE_BOOT;
    st->initialized = 1;
}

int magitek_load_wram(MagitekState *st, const uint8_t *buf, size_t len) {
    if (!st || !buf || len != MAGITEK_WRAM_SIZE) return -1;
    memcpy(st->wram, buf, len);
    st->initialized = 1;
    return 0;
}

int magitek_load_sram(MagitekState *st, const uint8_t *buf, size_t len) {
    if (!st || !buf || len != MAGITEK_SRAM_SIZE) return -1;
    memcpy(st->sram, buf, len);
    return 0;
}

void magitek_step(MagitekState *st, uint16_t joypad, uint32_t frames) {
    if (!st) return;
    if (!st->initialized) magitek_reset(st);
    for (uint32_t i = 0; i < frames; ++i) {
        st->prev_joypad = st->joypad;
        st->joypad = joypad;
        st->frame_count += 1;
        /* Original field RNG advances only when Rand is called. No per-frame increment. */

        if (st->mode == MG_MODE_BOOT && st->frame_count >= 180u) {
            st->mode = MG_MODE_TITLE;
        } else if (st->mode == MG_MODE_TITLE && (joypad & BTN_START) && !(st->prev_joypad & BTN_START)) {
            st->mode = MG_MODE_FIELD;
        } else if (st->mode == MG_MODE_FIELD || st->mode == MG_MODE_MENU) {
            magitek_field_step(st);
        }
    }
}

/* Field Rand (field/reset.asm): caller supplies a local ROM-extracted table. */
int magitek_field_rand(MagitekState *st, const uint8_t *table, size_t size) {
    if (!st || !table || size != 256) return -1;
    st->wram[WRAM_RNG_CURSOR]++;
    return table[st->wram[WRAM_RNG_CURSOR]];
}
int magitek_get_character(const MagitekState *st, unsigned slot, uint8_t *out, size_t size) {
    if (!st || !out || slot >= 16 || size != 37) return -1;
    memcpy(out, &st->wram[0x1600u + slot * 37u], 37);
    return 0;
}
