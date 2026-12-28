#ifndef MAGITEK_C1_PIECE_H
#define MAGITEK_C1_PIECE_H
/* As pecas de um golpe na tela da batalha: os campos de cada uma e a leitura do roteiro.
 * Usado so por magitek_c1j.c, magitek_c1k.c e magitek_c1l.c. */
#include <stdint.h>
#include <string.h>

static inline unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static inline void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static inline void add16(uint8_t *p, unsigned v){ wr16(p, rd16(p) + v); }
#define C1(a) (0x10000u + (a))
#define C2(a) (0x20000u + (a))

/* ---- campos de cada peca ---- */
enum {
    ACTIVE = 0x6a2e, WAIT = 0x6a34, FRAME = 0x6a36, FROM = 0x6a38, TO = 0x6a39, AT_X = 0x6a3a, AT_Y = 0x6a3c,
    START_X = 0x6f7e, START_Y = 0x6f80, END_X = 0x6f82, END_Y = 0x6f84, LAYER = 0x6f86, FLIP = 0x6f87, SIDE = 0x6f88,
    LOOP = 0x6f89, TURNS = 0x6f8b, ART = 0x6f8c, ART_WAIT = 0x6f8d,
    MOVE_X = 0x74ce, MOVE_Y = 0x74d0, WIDE = 0x74d2, TALL = 0x74d3, PRIORITY = 0x74d5,
    REST = 0x74d6, LEFT = 0x74d7, ANGLE = 0x74d8, RADIUS = 0x74d9, SIGN_X = 0x74da, AIM = 0x74db, SIGN_Y = 0x74db, FAR = 0x74dc, FAR_Y = 0x74dd,
    HIDDEN = 0x64e7, KEEP_X = 0x64e8, KEEP_Y = 0x64ea, MARK = 0x64ec
};
static inline uint8_t *piece(uint8_t *w, unsigned field){ return w + field + rd16(w + 0x7af6); }
static inline unsigned foe_of(unsigned who){ return (who - 4) * 2 & 0xff; }          /* em que casa das tabelas de inimigos */
static inline unsigned order(const uint8_t *w, const uint8_t *rom, unsigned n){ return rom[((w[0x5d] << 16 | rd16(w + 0x5b)) + n) & 0x3fffff]; }
static inline unsigned order16(const uint8_t *w, const uint8_t *rom){ return order(w, rom, 0) | order(w, rom, 1) << 8; }
static inline void skip(uint8_t *w, unsigned n){ add16(w + 0x5b, n); }
static inline void again(uint8_t *w){ add16(w + 0x5b, 0xffff); }                     /* comando sem dado: devolve o byte */
static inline void repeat_from(uint8_t *w, const uint8_t *rom){ wr16(w + 0x22, order(w, rom, 1)); add16(w + 0x5b, 0u - rd16(w + 0x22)); }
static inline void go_to(uint8_t *w, const uint8_t *rom){ wr16(w + 0x5b, order16(w, rom) - 1); }
static inline void go_nth(uint8_t *w, const uint8_t *rom, unsigned n){ wr16(w + 0x22, 2 * n); skip(w, 2 * n); go_to(w, rom); }

#endif
