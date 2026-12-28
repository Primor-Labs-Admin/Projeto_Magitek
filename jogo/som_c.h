#ifndef SOM_C_H
#define SOM_C_H
/* O programa de som em C (native/src/magitek_spc.c), que manda no chip de audio. Um para cada copia do jogo. */
#include <stdbool.h>
#include "console.h"
#include "magitek_spc.h"
#define SOM_C_COPIAS 4
/* `novo`: console recem-ligado. Senao, segue do que esta na memoria de som. */
void som_c_liga(Console* s, bool novo);
void som_c_desliga(Console* s);
/* Deixa os registradores do processador de som onde o original estaria, para guardar o estado. false: no meio de um envio. */
bool som_c_prepara_estado(Console* s);
/* Nada em andamento: quem abrir um estado guardado agora continua exatamente como este. */
bool som_c_parado(const Console* s);
/* O programa, para quem quer calar a musica ou os efeitos; NULL se esta copia nao tem um. */
MgSpc* som_c(const Console* s);
/* Quem recebe os avisos de musica e efeito (magitek_spc.h) desta copia. Vale ate som_c_desliga. */
void som_c_ouve(const Console* s, MgSpcTell tell, void* user);
/* Copia do programa e do chip de um console, que anda por conta propria. */
typedef struct { ChipSom chip; MgSpc p; unsigned ocupado; } SomCopia;
bool som_c_copia(const Console* s, SomCopia* c);
void som_copia_ajeita(SomCopia* c); /* depois de mudar a copia de lugar na memoria */
void som_copia_anda(SomCopia* c);   /* um passo, do mesmo tamanho que no console: os mesmos pedidos dao o mesmo som */
#endif
