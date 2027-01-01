/* Batalha moderna: a arena ocupa a tela e as janelas do jogo viram paineis.
 *
 * Vale o mesmo principio do menu de campo: o jogo continua decidindo tudo e nada e escrito na memoria dele. Aqui os
 * botoes do jogador vao direto para o jogo; o que muda e so o desenho, feito a partir do que ele escreveu nas janelas. */
#ifndef JOGO_BATALHA_H
#define JOGO_BATALHA_H
#include <stdbool.h>
#include <stdint.h>
#include "nucleo.h"

void batalha_depois(Console* jogo); /* depois de cada quadro */
bool batalha_espera(void);       /* antes de cada quadro; true: o jogo fica parado neste */
extern bool batalha_conta_golpes; /* para os testes: escreve cada golpe */
bool batalha_ativa(void);        /* a arena deste quadro pode ser mostrada? */
void batalha_desenha(const uint32_t* original);

/* leitura (batalha_leitura.c) */
#define BAT_LINHAS 24
typedef struct { int y, camada; uint8_t letra[32], cor[32]; } LinhaTexto; /* letra: codigo do jogo, ff = vazio */
extern LinhaTexto bat_linha[BAT_LINHAS];
extern int bat_linhas;
extern char bat_aviso[4][64]; /* janela de cima, uma frase por linha */
extern int bat_avisos;
extern char bat_fala[4][64]; /* conversa no meio da luta, na janela de baixo */
extern int bat_falas;         /* -1: ha uma fala, mas nao deu para ler */
extern bool bat_aviso_cru;    /* parte do texto nao foi reconhecida */
extern bool bat_aviso_curto;  /* nome de golpe, e nao fala */
void bat_le(const Video* v);
void bat_mostra(void);
extern int batalha_vozes;               /* 0: desligadas; 1: as vezes; 2: todas */
#endif
