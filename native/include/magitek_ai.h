#ifndef MAGITEK_AI_H
#define MAGITEK_AI_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Enemy AI scripts and attack names, read straight from caller-owned ROM bytes (headerless FF3 USA 1.0, HiROM).
 * No game data is stored or embedded: every function reads what the caller passes (the user's own ROM).
 * Layout (file offsets; found by the Magitek oracle and confirmed against CPU reads, see docs/gd210/ia_inimigos.md):
 *   0xF8400  384 x u16 : offset of each enemy's script, relative to 0xF8700
 *   0xF8700  scripts   : per enemy a MAIN script then a COUNTER script, each ended by 0xFF
 *   0x26F7B9 attack names, 10 bytes each, attack id = 0x51 + index (ids < 0x51 are spells/espers, not read here)
 * Return 1 on success, 0 on bad arguments or out-of-range reads. */
#define MAGITEK_AI_ENEMIES 384
typedef struct {
    uint32_t main_off, main_len;       /* file offset / length of the main script, including the final 0xFF */
    uint32_t counter_off, counter_len; /* same for the counter script (usually just 0xFF) */
} magitek_ai_scripts;
typedef enum {
    MAGITEK_AI_END = 0,      /* 0xFF  end of script */
    MAGITEK_AI_WAIT = 1,     /* 0xFD  do nothing this turn (meaning inferred, not yet proven) */
    MAGITEK_AI_SEP = 2,      /* 0xFE  separator between choices (meaning inferred, not yet proven) */
    MAGITEK_AI_ATTACK = 3,   /* byte < 0xF0: one attack id in a[0] */
    MAGITEK_AI_RANDOM3 = 4,  /* 0xF0: random pick among a[0..2] (0xFE = nothing) */
    MAGITEK_AI_TARGET = 5,   /* 0xF1 xx */
    MAGITEK_AI_COND = 6,     /* 0xFC cc a b */
    MAGITEK_AI_OTHER = 7,    /* unknown byte */
    MAGITEK_AI_ATTACK_F4 = 8,/* 0xF4: random pick among a[0..2], issued as command 0 (read from the game's handler at C2:1B1C) */
    MAGITEK_AI_ATTACK_F6 = 9,/* 0xF6: command 1 or 8 (a[0]==0 ? 1 : 8) with attack in a[1]/a[2] (handler C2:1B05) */
    MAGITEK_AI_QUEUE = 10    /* 0xF2 F3 F5 F7 F8 F9 FA FB: queue an internal battle action; its code is in queue_code */
} magitek_ai_kind;
typedef struct { magitek_ai_kind kind; uint8_t op; uint8_t a[3]; uint8_t nargs; uint32_t off; uint8_t queue_code; } magitek_ai_cmd;
/* Internal action code queued by 0xF2..0xFB (from the game's handlers: F2=0x20 F3=0x21 F5=0x24 F7=0x23 F8=0x2E F9=0x2F FA=0x2B FB=0x30), 0 if none. */
unsigned magitek_ai_queue_code(uint8_t op);
/* Short English identifier for what the game does with a queued code (read from its handlers); "unread" where not read yet. */
const char *magitek_ai_queue_name(unsigned code);
int magitek_ai_scripts_of(const uint8_t *rom, size_t size, unsigned enemy_id, magitek_ai_scripts *out);
/* Decode the command that starts at file offset *pos and advance it. Returns 0 at the end of the buffer. */
int magitek_ai_next(const uint8_t *rom, size_t size, uint32_t *pos, magitek_ai_cmd *cmd);
/* Verify, against the ROM, the dispatch/length tables this decoder was derived from (C2:1D8F, C2:1D55, C2:1DAF). Returns 1 if they match. */
int magitek_ai_tables_match(const uint8_t *rom, size_t size);
/* Collect the attack ids a script can use (RANDOM3 args and bare attack bytes; 0xFE/0xFD excluded), unique, in order.
 * Returns how many were written to ids (up to cap). */
unsigned magitek_ai_attacks_of(const uint8_t *rom, size_t size, unsigned enemy_id, uint8_t *ids, unsigned cap);
/* Attack name as plain ASCII (FF6 text decoded). ids below 0x51 return 0. */
int magitek_ai_attack_name(const uint8_t *rom, size_t size, unsigned attack_id, char *out, size_t cap);
#ifdef __cplusplus
}
#endif
#endif
