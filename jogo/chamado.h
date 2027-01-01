/* "Enviar chamado": a pessoa relata um bug, sugere ou pede algo sem sair do programa.
 *
 * So sai do computador o que esta na tela, e so quando ela escolhe Enviar. Regras na biblia, secao "Enviar chamado". */
#ifndef JOGO_CHAMADO_H
#define JOGO_CHAMADO_H
#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

#define CHAMADO_AJUDA "Relate um bug, dê uma sugestão ou peça uma inclusão. O texto vai direto para o canal, sem sair daqui."

extern bool chamado_ensaio;                /* roteiro de teste: so fala com 127.0.0.1, nunca com o formulario */
const char* chamado_versao(void);          /* a versao do programa, ou "não sei" */
void chamado_abre(void);
bool chamado_aberto(void);
/* Teclado, texto e mouse, com o ponto do mouse ja em unidades da tela. Com a janela aberta, nada disto chega ao jogo. */
void chamado_evento(const SDL_Event* e, float x, float y);
void chamado_quadro(uint32_t controle);    /* um quadro; so os botoes do controle, porque o teclado escreve */
void chamado_desenha(void);
#endif
