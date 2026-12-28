/* O motor em C: o codigo do jogo e do som reescritos em native/, no lugar dos dois processadores do console. O chip de
 * video, o de audio e o DMA sao os do LakeSnes. Cada copia do jogo tem o seu motor, e cabem MOTOR_C_COPIAS. */
#ifndef JOGO_MOTOR_C_H
#define JOGO_MOTOR_C_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "snes.h"
#define MOTOR_C_COPIAS 4
/* Console recem-ligado; `rom` sao os 3 MB, sem cabecalho, e tem de continuar viva. O save tem de entrar antes do primeiro quadro. */
bool motor_c_liga(Snes* s, const uint8_t* rom);
void motor_c_desliga(Snes* s);
bool motor_c_dono(const Snes* s); /* esta copia tem motor e ele esta andando? */
/* Um quadro, ate o comeco do apagar da tela. `botoes` sao os que ja estao no controle do console. */
void motor_c_quadro(Snes* s, uint32_t botoes);

/* PONTOS. O que o jogo em C sabe so cabe num arquivo quando ele descansa: parado no mapa, a pe no mapa-mundi ou na nave.
 * No resto (luta, menu, loja, cena), o ponto leva o ultimo descanso e os botoes apertados desde ele, e abrir e jogar de
 * novo esse pedaco, sem mostrar. No descanso, o arquivo e um estado comum do LakeSnes. */
bool motor_c_descansa(const Snes* s);
uint8_t* motor_c_guarda(Snes* s, int* n);                 /* memoria de malloc; NULL se faz tempo demais que o jogo nao descansa */
/* ANTES: so deu para voltar ao descanso. ANTIGO: estado de quando havia processador, no meio de algo. NAO e ANTIGO deixam o jogo como estava. */
typedef enum { MOTOR_C_NAO, MOTOR_C_ANTIGO, MOTOR_C_ABRIU, MOTOR_C_ANTES } MotorC_Abre;
MotorC_Abre motor_c_abre(Snes* s, const uint8_t* d, int n, unsigned* faltam); /* `faltam`: quadros que o chamador refaz com motor_c_refaz; NULL: refaz tudo aqui */
/* Refaz ate `quadros` do que falta; quando acaba, faltam = 0 e a resposta e a final. */
MotorC_Abre motor_c_refaz(Snes* s, unsigned quadros, unsigned* faltam);
void motor_c_troca_save(Snes* s, const uint8_t* save);    /* 8 KB, com o jogo andando */

/* A primeira troca dos mods que mexe em codigo do jogo e que o motor em C nao conhece; -1 se nenhuma. */
long motor_c_troca_codigo(const uint8_t* limpa, const uint8_t* nova);

/* So para as ferramentas de conferencia: liga o C sobre um estado que ja esta no nucleo. Falso se ele nao esta em descanso. */
bool motor_c_assume(Snes* s, const uint8_t* rom);
#endif
