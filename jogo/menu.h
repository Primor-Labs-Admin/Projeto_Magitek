/* Menu de campo moderno.
 *
 * O menu original continua rodando, escondido, e e ele que aplica as regras: esta parte so aperta os botoes dele e
 * desenha a interface nova a partir da memoria do jogo. Assim nada e escrito na memoria do jogo, e uma gravacao feita
 * com o menu novo se reproduz em qualquer nucleo igual, sem conhecer este programa. */
#ifndef JOGO_MENU_H
#define JOGO_MENU_H
#include <stdbool.h>
#include <stdint.h>
#include "largo.h"
#include "nucleo.h"

void menu_inicia(Console* jogo, Console* cenario);
/* Chamado antes de cada quadro: recebe os botoes do jogador, devolve os que o jogo deve receber. */
uint32_t menu_botoes(uint32_t jogador);
/* Chamado depois de cada quadro do jogo. */
void menu_depois(int brilho);
/* Imagem que deve ficar atras da interface (NULL = a do proprio jogo) */
const Quadro* menu_cenario(void);
bool menu_cenario_mudou(void); /* desde a ultima pergunta */
float menu_abertura(void); /* 0 fechado, 1 aberto */
int menu_pressa(void);     /* quantos quadros do jogo rodar para cada um da tela */
void menu_desenha(const uint32_t* original);
bool menu_parado(void);    /* fechado, ou aberto na lista principal: hora em que da para pausar */
void menu_retoma(const uint32_t* fundo); /* o estado carregado foi guardado com o menu aberto? volta a ele, com este cenario */
void menu_esquece(void);   /* depois de carregar um estado ou religar */
extern bool menu_moderno;  /* false = menu de 1994 */
void icone_do_item(int id, float x, float y, float lado, float opaco); /* pelo tipo: arma, protecao, consumivel... */
#endif
