/* Modo Magitek: a abertura e a luta do Whelk refeitas em 3D no Blender, no lugar das de 1994.
 *
 * As cenas sao filmes curtos da pasta "luta3d", ao lado do programa (MPEG-1, lidos por externo/pl_mpeg.h). O jogo continua
 * decidindo tudo: quem age, o golpe, o alvo e o dano saem da memoria dele, e aqui so se escolhe que filme mostrar. */
#ifndef JOGO_LUTA3D_H
#define JOGO_LUTA3D_H
#include <stdbool.h>
#include <stdint.h>
#include "console.h"

extern bool modo_magitek;                  /* a opcao dos ajustes */
void luta3d_prepara(const char* pasta);    /* sem a pasta, o jogo fica como era */
bool luta3d_tem(void);

/* ---- a luta ---- */
void luta3d_depois(bool em_batalha);       /* depois de cada quadro do jogo */
bool luta3d_ativa(void);                   /* a luta de agora e uma das refeitas */
bool luta3d_ocupada(void);                 /* um golpe ainda esta na tela: o proximo espera por ele */
void luta3d_golpe(int quem, int comando, int golpe, int na_equipe, int nos_monstros);
void luta3d_passa(void);                   /* um quadro com o jogo parado */
void luta3d_desenha(void);
void luta3d_numeros(void);                 /* dano e cura, por cima de tudo */
void luta3d_lugar(int quem, float* x, float* y); /* alto da cabeca, em unidades da tela */

/* ---- o prologo e a marcha ---- */
/* o prologo: o jogo segue por baixo, com os textos, a musica e os tempos dele; o filme so toma o lugar do mapa */
void prologo_depois(Console* jogo, int brilho);
void prologo_esquece(void);
bool prologo_desenha(bool traduzido);    /* false: nao e hora dele */
#endif
