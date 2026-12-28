/* Musicas e efeitos do jogador no lugar dos do jogo: arquivos .mp3, .ogg ou .wav numa pasta, um por som. */
#ifndef JOGO_SONS_H
#define JOGO_SONS_H
#include <stdbool.h>
#include <stdint.h>
#include "console.h"

void sons_prepara(const char* pasta);      /* le os nomes; na primeira vez cria a pasta, com as instrucoes */
void sons_liga(Console* jogo);             /* troca os sons desta copia do jogo; NULL: de nenhuma */
void sons_situa(void);                     /* a copia abriu um ponto guardado: segue do que estava tocando nele */
void sons_mistura(int16_t* a, int n, int taxa); /* soma os arquivos ao som do jogo (estereo, no lugar) */
/* Um dos 16 sons fixos do jogo (cursor, erro...), tocado pela interface: a partida nao fica sabendo. */
enum { SOM_CURSOR = 1, SOM_ERRO = 2 };
void sons_fixo(int qual);
const char* sons_agora(void);              /* "Música 24 · Efeito 1B", para saber que nome dar ao arquivo */
int sons_quantos(void);
#endif
