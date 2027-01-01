/* Tela larga: o que o jogo teria mostrado dos lados se a tela do Super Nintendo fosse mais larga.
 *
 * Nada e esticado nem inventado, e nada e escrito no jogo. No campo, os lados saem do mapa inteiro, que esta na memoria,
 * e as pessoas de la, das fichas delas; no mapa-mundi, da memoria de video, que ja guarda quatro telas de terreno. */
#ifndef JOGO_LARGO_H
#define JOGO_LARGO_H
#include <stdbool.h>
#include <stdint.h>
#include "nucleo.h"

#define LARGO_LADO 96                       /* colunas a mais de cada lado, no maximo: da para 21:9 */
#define LARGO_MEIO (TELA_L - 16)            /* o jogo esconde 8 colunas de cada lado */
#define LARGO_L (LARGO_MEIO + 2 * LARGO_LADO)

/* lado: quantas colunas de cada lado valem, em volta das LARGO_MEIO do centro. 0 = so a imagem original, com as
 * TELA_L colunas no centro. */
typedef struct { int lado; uint32_t px[TELA_A][LARGO_L]; } Quadro;

extern int largo_quer;                      /* colunas de cada lado que a janela pede; 0 = desligado */
void largo_pega(const Console* s, Quadro* q, const uint32_t* meio); /* o ultimo quadro deste nucleo; meio = TELA_L x TELA_A */
void largo_estreito(Quadro* q, const uint32_t* imagem);          /* uma imagem comum, sem lados */
void largo_centro(const Quadro* q, uint32_t* imagem);            /* as TELA_L colunas do centro */
extern bool largo_confere;                  /* teste: compara o meio com a tela original */
extern long largo_pontos, largo_erros;

/* ---- entre largo.c e campo_fora.c ---- */
typedef struct { uint16_t oam[256]; uint8_t alto[32]; int desvio; } Lista; /* sprites; somar desvio ao x */
void campo_fora(const uint8_t* ram, const uint8_t* rom, Lista fora[2]);    /* quem o jogo deixou de desenhar, a esquerda e a direita */
void campo_so_um(const uint8_t* ram, const uint8_t* rom, int o, int cx, int cy, uint16_t oam[256], uint8_t alto[32]); /* para sala3d.c */
#endif
