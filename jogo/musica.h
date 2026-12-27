/* A musica do menu inicial: toca uma vez do comeco e depois repete um trecho. */
#ifndef JOGO_MUSICA_H
#define JOGO_MUSICA_H
#include <stdbool.h>
#include <stdint.h>

void musica_recomeca(void);
bool musica_som(int16_t* estereo, int n, int taxa); /* false se nao ha musica */
#endif
