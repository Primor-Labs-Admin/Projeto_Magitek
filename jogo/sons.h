/* Musicas e efeitos do jogador no lugar dos do jogo: arquivos .mp3, .ogg ou .wav numa pasta, um por som. */
#ifndef JOGO_SONS_H
#define JOGO_SONS_H
#include <stdbool.h>
#include <stdint.h>
#include "console.h"

void sons_prepara(const char* pasta);      /* le os nomes; na primeira vez cria a pasta, com as instrucoes */
void sons_liga(Console* jogo);             /* troca os sons desta copia do jogo; NULL: de nenhuma */
void sons_situa(void);                     /* a copia abriu um ponto guardado: segue do que estava tocando nele */
/* A mistura pode andar em outro nucleo (linha.c). Tudo o mais aqui e do nucleo do jogo, que chama sons_quadro de vez em quando. */
void sons_quadro(void);
extern void (*sons_calou)(int quais);     /* a cada mudanca: 1 a musica do jogo, 2 os efeitos, 4 os sons fixos */
void sons_mistura(int16_t* a, int n, int taxa); /* soma os arquivos ao som do jogo (estereo, no lugar) */
/* Um dos 16 sons fixos do jogo (cursor, erro...), tocado pela interface: a partida nao fica sabendo. */
enum { SOM_CURSOR = 1, SOM_ERRO = 2 };
void sons_fixo(int qual);
/* Enquanto a interface aperta os botoes de um menu escondido: os sons fixos do jogo se calam, e sons_colhe diz qual ele
 * pediu desde a ultima vez (-1: nenhum), para a interface tocar um so por gesto do jogador. */
void sons_segura(bool sim);
int sons_colhe(void);
extern int sons_fixos;                     /* quantos ja tocaram, do jogo e da interface: para os testes */
const char* sons_agora(void);              /* "Música 24 · Efeito 1B", para saber que nome dar ao arquivo */
int sons_quantos(void);
#endif
