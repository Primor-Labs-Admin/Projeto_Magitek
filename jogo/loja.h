/* Lojas na interface nova. Como no menu, a loja original continua rodando escondida, recebe os mesmos botoes e faz as
 * contas; aqui so se le a memoria dela e se desenha. */
#ifndef JOGO_LOJA_H
#define JOGO_LOJA_H
#include <stdbool.h>
#include <stdint.h>
#include "largo.h"

void loja_depois(int brilho);               /* depois de cada quadro do jogo */
void loja_lembra(const Quadro* imagem);   /* a cena do campo, para ficar atras do vidro */
const Quadro* loja_fundo(void);           /* a cena lembrada, enquanto a loja estiver aberta; senao NULL */
float loja_abertura(void);
void loja_desenha(void);
void loja_esquece(void);
void loja_retoma(const uint32_t* fundo);     /* estado carregado: se for numa loja, esta e a cena de tras */
#endif
