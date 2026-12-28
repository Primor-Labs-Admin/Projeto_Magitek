/* O motor em C: o codigo do jogo reescrito em native/, no lugar do processador do LakeSnes. Video e som continuam os do
 * LakeSnes. So existe quando o programa e montado com `make MOTOR_C=1`; sem isso, motor_c_existe e falso e nada muda. */
#ifndef JOGO_MOTOR_C_H
#define JOGO_MOTOR_C_H
#include <stdbool.h>
#include <stdint.h>
#include "snes.h"
extern const bool motor_c_existe;
void motor_c_liga(Snes* s, const uint8_t* rom); /* do ligar o console; `rom` sao os 3 MB, sem cabecalho, e tem de continuar viva */
void motor_c_desliga(void);
bool motor_c_dono(const Snes* s);               /* e o C que esta rodando esta copia do jogo agora? */
void motor_c_quadro(void);                      /* um quadro, ate o comeco do apagar da tela */
/* Um estado foi carregado por cima: o processador segue so ate o primeiro quadro do mapa ou do mapa-mundi, e dali e o C. */
void motor_c_espera(void);
void motor_c_confere(Snes* s);                  /* depois de cada quadro do processador */
/* Antes de copiar o estado: deixa os registradores do processador como o original os teria aqui. Falso no meio de uma
 * luta, de um menu ou de uma cena propria: ai o que o C sabe nao cabe num arquivo. */
bool motor_c_prepara_estado(void);
/* A primeira troca dos mods que mexe em codigo do jogo, que o motor em C nao le; -1 se todas sao de dados. */
long motor_c_troca_codigo(const uint8_t* limpa, const uint8_t* nova);
#endif
