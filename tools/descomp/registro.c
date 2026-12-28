/* As escritas do jogo em C nos registradores do console, na ordem, para o conferidor: `n` e `h` contam e resumem todas, `v`
 * guarda as primeiras. */
#include <stdint.h>
#define ESCRITAS 0x400000
typedef struct { uint32_t n, h, v[ESCRITAS]; uint8_t eco[4], mudo; } Registro;
/* As portas do som ($2140 a $2143) devolvem o ultimo valor posto nelas, como faz o programa de som a cada envio;
 * enquanto so se escreveu FF F0, respondem AA BB (pronto para receber). `mudo`: nao responde ao fim de um envio. */
uint8_t hw_eco(void *user, unsigned qual){
    const Registro *r = user;
    if(qual < 2 && r->eco[0] == 0xff && r->eco[1] == 0xf0 && r->n < 64) return qual ? 0xbb : 0xaa;
    return r->mudo && !qual && r->eco[0] == 0xf0 && r->eco[1] == 0xf0 ? 0 : r->eco[qual & 3];
}
void hw_anota(void *user, uint16_t reg, uint8_t v){
    Registro *r = user; uint32_t e = (uint32_t)reg << 8 | v;
    if(reg >= 0x2140 && reg < 0x2144) r->eco[reg & 3] = v;
    if(r->n < ESCRITAS) r->v[r->n] = e;
    r->n++; r->h = (r->h ^ e) * 16777619u;
}
