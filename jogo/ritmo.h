/* O passo do programa: quantos quadros do jogo cabem entre duas imagens da tela, e quanto som pedir em cada um.
 * So contas, sem SDL: tests/ritmo_teste.c simula telas e placas de som com elas. */
#ifndef JOGO_RITMO_H
#define JOGO_RITMO_H

#define TAXA 48000
#define QUADROS_POR_SEGUNDO 60.0988
#define SOM_ALVO 2400  /* amostras a espera na fila: 50 ms, o que tres quadros atrasados gastam */
#define SOM_MAIOR 7200 /* ate onde a fila cresce quando a placa puxa o som em pedacos grandes */

/* devido: quadros que faltam andar; passou: segundos desde a ultima vez. Devolve quantos andar agora, de 0 a 4. */
int ritmo_quadros(double* devido, double passou);

/* comece com zeros; parou = 1 quando o som parou de proposito, para a fila vazia nao parecer uma falha */
typedef struct { double media, sobra; int alvo, parou, secou; } RitmoSom; /* secou: quantas vezes faltou som */
/* fila: amostras a espera antes deste quadro; vem: quadros que ainda andam logo depois dele. Devolve quantas amostras
 * pedir; *calado: quantas de silencio por antes, para a fila recomecar cheia depois de secar. */
int ritmo_som(RitmoSom* r, int fila, int vem, int* calado);
#endif
