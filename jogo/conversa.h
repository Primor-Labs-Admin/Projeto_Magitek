/* Janela de texto do campo (conversas, escolhas e nome do lugar) na interface nova.
 *
 * O jogo continua escrevendo na janela dele, escondida. A cada quadro esta parte refaz, a partir da ROM e da memoria,
 * os mesmos passos que o jogo deu desde o comeco da fala, e assim sabe que letras estao na tela. Se as contas nao
 * baterem com as do jogo, a janela original aparece como sempre. */
#ifndef JOGO_CONVERSA_H
#define JOGO_CONVERSA_H
#include <stdbool.h>
#include <stdint.h>
#include "nucleo.h"

void conversa_antes(void);             /* antes de cada quadro do jogo */
void conversa_depois(void);
void conversa_cena(uint32_t* imagem);  /* tira a janela original da imagem do jogo */
void conversa_desenha(void);
void conversa_esquece(void);
const char* conversa_lugar(void);       /* o nome do mapa atual, ou "" se ele nao tem */
void conversa_mostra(void);            /* testes: o que esta na janela e quantos quadros nao bateram com o jogo */
#endif
