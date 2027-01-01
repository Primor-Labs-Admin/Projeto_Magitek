/* O som da partida num nucleo so dele: tira de um espelho do jogo (espelho.h) um quadro de som de cada vez, no passo do
 * relogio, e poe na fila da placa. Desenhar ou ler o disco devagar nao cala a musica. */
#ifndef JOGO_LINHA_H
#define JOGO_LINHA_H
#include <SDL.h>
#include <stdbool.h>
#include "console.h"

bool linha_abre(SDL_AudioDeviceID placa); /* false: sem outro nucleo; o som anda dentro de linha_quadro */
void linha_fecha(void);
void linha_liga(Console* jogo);           /* a partida que se ouve; NULL: nenhuma */
void linha_quadro(bool toca, int quadros); /* depois de cada volta do jogo, com quantos quadros ela andou; toca = false: calado (pausa, menu inicial) */
void linha_espera(int modo);              /* 1: o jogo parou por um instante e a musica segue; 2: um filme no lugar do jogo, so com os sons de sons.h; 0: normal */
int linha_faltas(void);                   /* quantas vezes a fila da placa secou */
#endif
