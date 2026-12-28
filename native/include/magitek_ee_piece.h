#ifndef MAGITEK_EE_PIECE_H
#define MAGITEK_EE_PIECE_H
/* Leituras e contas comuns as rotinas do mapa-mundi (banco EE). Usado so por magitek_ee*.c. */
#include <stdint.h>
#include <string.h>

static inline unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static inline void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static inline void add16(uint8_t *p, unsigned v){ wr16(p, rd16(p) + v); }
static inline int minus(unsigned v){ return v >> 15 & 1; }                     /* sinal de um valor de 16 bits */
static inline int below(unsigned v, unsigned limit){ return minus(v - limit); }   /* a comparacao com sinal que o original faz */
static inline unsigned divided(unsigned a, unsigned by){ return by ? (a & 0xffff) / by : 0xffff; }
#define EE(a) (0x2e0000u + (a))
#define HIGH 0x10000u                                                          /* banco 7F */
#define SINE 0x2ffef1u                                                         /* seno de 0 a 269 graus; o cosseno comeca 90 adiante */
#define COSINE 0x2fff4bu
#define CHANCE 0x00fd00u                                                       /* 256 numeros sorteados */

/* ---- onde ficam as coisas ---- */
enum {
    MODE = 0x20,                                                               /* 1 nave, 2 chocobo, 3 a pe, 4 canal submarino */
    LIGHT_GOAL = 0x22, LIGHT = 0x23, FRAME_DONE = 0x24, SPEED = 0x26, TURN = 0x29, CLIMB = 0x2d, HEIGHT = 0x2f,
    AT_X = 0x34, AT_Y = 0x38, PASSED_X = 0x3c, PASSED_Y = 0x40, ROW_AT = 0x44, COLUMN_AT = 0x46,
    SPIN = 0x70, HEADING = 0x73, TILT = 0x83, HORIZON = 0x85, TOP = 0x87,
    TILE = 0xc2, TASKS = 0xca, STEP_X = 0xe3, STEP_Y = 0xe5, SCRIPT = 0xe7, STATE = 0xe8, FLAGS = 0xe9, FACING = 0xf6,
    ARGS = 0x11f6, WORLD = 0x1f64, SHOWN = 0x1eb6, FOUND = 0x1eb7,
    OAM = 0x6b30, THINGS = 0xb5d0, SHADES = 0xe000
};

/* O que um quadro do laco pede em seguida: outro quadro, voltar ao campo, chegar de novo, a nave ou o canal. */
enum { STAY, LEAVE, AGAIN, SHIP, TRENCH };

#endif
