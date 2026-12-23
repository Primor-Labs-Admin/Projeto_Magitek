#include "magitek_ai.h"
#include <string.h>
#define PTR_TAB 0xF8400u
#define SCRIPT_BASE 0xF8700u
#define NAMES_OFF 0x26F7B9u
/* Byte counts come from the game's own interpreter: length table at file 0x021DAF (C2:1DAF), indexed by opcode-0xF0,
 * values include the opcode byte. Do not edit by hand; tests/test_ai_native.py checks them against the user's ROM. */
static int nargs_op(uint8_t op) {
    static const uint8_t len[16] = {4, 2, 4, 3, 4, 4, 4, 2, 3, 4, 4, 3, 4, 1, 1, 1};
    return len[op - 0xF0] - 1;
}
unsigned magitek_ai_queue_code(uint8_t op) {
    switch (op) { case 0xF2: return 0x20; case 0xF3: return 0x21; case 0xF5: return 0x24; case 0xF7: return 0x23;
        case 0xF8: return 0x2E; case 0xF9: return 0x2F; case 0xFA: return 0x2B; case 0xFB: return 0x30; default: return 0; }
}
const char *magitek_ai_queue_name(unsigned code) {
    switch (code) { case 0x20: return "change_formation";      /* C2:5072 writes $11E0 and rebuilds the enemy slots */
        case 0x21: return "animation_10";                      /* C2:50D1 */
        case 0x23: return "animation_0F";                      /* C2:4F57 */
        case 0x24: return "enemy_state_change";                /* C2:4F97, sub-op in arg2 (0 heal+return, 1 remove, 2 return, ...) */
        case 0x2E: return "variable_add_or_set";               /* C2:1DFA */
        case 0x2F: return "variable_bit_toggle_set_clear";     /* C2:1E1A */
        case 0x30: return "misc_sub_command";                  /* C2:1E5E, sub-op in arg1 (0..13) */
        case 0x2B: return "unread";                            /* C2:642D */
        default: return "unknown"; }
}
int magitek_ai_tables_match(const uint8_t *rom, size_t size) {
    static const uint16_t ops[16] = {0x1b22,0x1b47,0x1b6e,0x1b66,0x1b1c,0x1b57,0x1b05,0x1b8e,0x1b72,0x1b76,0x1ba0,0x1b6a,0x1a91,0x1a74,0x1a7b,0x1a7b};
    static const uint8_t len[16] = {4, 2, 4, 3, 4, 4, 4, 2, 3, 4, 4, 3, 4, 1, 1, 1};
    if (!rom || size < 0x021DBF) return 0;
    for (int i = 0; i < 16; i++) { if (rom[0x021DAF+i] != len[i]) return 0; if ((rom[0x021D8F+2*i] | (rom[0x021D8F+2*i+1] << 8)) != ops[i]) return 0; }
    return 1;
}
int magitek_ai_next(const uint8_t *rom, size_t size, uint32_t *pos, magitek_ai_cmd *c) {
    if (!rom || !pos || !c || *pos >= size) return 0;
    uint32_t p = *pos; uint8_t b = rom[p]; memset(c, 0, sizeof *c); c->off = p; c->op = b;
    if (b == 0xFF) { c->kind = MAGITEK_AI_END; p += 1; }
    else if (b == 0xFD) { c->kind = MAGITEK_AI_WAIT; p += 1; }
    else if (b == 0xFE) { c->kind = MAGITEK_AI_SEP; p += 1; }
    else if (b < 0xF0) { c->kind = MAGITEK_AI_ATTACK; c->a[0] = b; c->nargs = 1; p += 1; }
    else if (b == 0xFC) { if (p + 3 >= size) return 0; c->kind = MAGITEK_AI_COND; c->a[0] = rom[p+1]; c->a[1] = rom[p+2]; c->a[2] = rom[p+3]; c->nargs = 3; p += 4; /* len[0xC]=4 */ }
    else { int n = nargs_op(b); if (p + 1 + n > size) return 0;
        c->kind = b == 0xF0 ? MAGITEK_AI_RANDOM3 : b == 0xF1 ? MAGITEK_AI_TARGET : b == 0xF4 ? MAGITEK_AI_ATTACK_F4 : b == 0xF6 ? MAGITEK_AI_ATTACK_F6 : magitek_ai_queue_code(b) ? MAGITEK_AI_QUEUE : MAGITEK_AI_OTHER;
        c->queue_code = (uint8_t)magitek_ai_queue_code(b);
        c->nargs = (uint8_t)n; for (int i = 0; i < n && i < 3; i++) c->a[i] = rom[p+1+i]; p += 1 + n; }
    *pos = p; return 1;
}
int magitek_ai_scripts_of(const uint8_t *rom, size_t size, unsigned id, magitek_ai_scripts *o) {
    if (!rom || !o || id >= MAGITEK_AI_ENEMIES || size < SCRIPT_BASE + 2) return 0;
    uint32_t p = PTR_TAB + 2 * id; uint32_t rel = rom[p] | (rom[p+1] << 8); uint32_t pos = SCRIPT_BASE + rel;
    uint32_t start[2], end[2];
    for (int k = 0; k < 2; k++) { start[k] = pos; magitek_ai_cmd c;
        for (;;) { if (!magitek_ai_next(rom, size, &pos, &c)) return 0; if (c.kind == MAGITEK_AI_END) break; }
        end[k] = pos; }
    o->main_off = start[0]; o->main_len = end[0] - start[0]; o->counter_off = start[1]; o->counter_len = end[1] - start[1];
    return 1;
}
unsigned magitek_ai_attacks_of(const uint8_t *rom, size_t size, unsigned id, uint8_t *ids, unsigned cap) {
    magitek_ai_scripts s; unsigned n = 0; if (!ids || !magitek_ai_scripts_of(rom, size, id, &s)) return 0;
    uint32_t spans[2][2] = {{s.main_off, s.main_off + s.main_len}, {s.counter_off, s.counter_off + s.counter_len}};
    for (int k = 0; k < 2; k++) { uint32_t pos = spans[k][0]; magitek_ai_cmd c;
        while (pos < spans[k][1] && magitek_ai_next(rom, size, &pos, &c)) {
            int cnt = (c.kind == MAGITEK_AI_RANDOM3 || c.kind == MAGITEK_AI_ATTACK_F4) ? 3 : c.kind == MAGITEK_AI_ATTACK ? 1 : 0;
            for (int i = 0; i < cnt; i++) { uint8_t a = c.a[i]; if (a == 0xFE || a == 0xFD || a == 0xFF) continue;
                unsigned j; for (j = 0; j < n; j++) if (ids[j] == a) break;
                if (j == n && n < cap) ids[n++] = a; } } }
    return n;
}
int magitek_ai_attack_name(const uint8_t *rom, size_t size, unsigned aid, char *out, size_t cap) {
    if (!rom || !out || cap < 11 || aid < 0x51 || aid > 0xFF) return 0;
    uint32_t p = NAMES_OFF + 10u * (aid - 0x51); if (p + 10 > size) return 0; size_t n = 0;
    for (int i = 0; i < 10; i++) { uint8_t b = rom[p+i]; char ch;
        if (b == 0xFF) break;
        if (b >= 0x80 && b <= 0x99) ch = (char)('A' + b - 0x80); else if (b >= 0x9A && b <= 0xB3) ch = (char)('a' + b - 0x9A);
        else if (b >= 0xB4 && b <= 0xBD) ch = (char)('0' + b - 0xB4); else if (b == 0xC4 || b == 0xC5) ch = '-';
        else if (b == 0xFE || b == 0xBF) ch = ' '; else if (b == 0xBE) ch = '!'; else if (b == 0xC3) ch = '.'; else ch = '?';
        out[n++] = ch; }
    out[n] = 0; return 1;
}
