#ifndef SOM_C_H
#define SOM_C_H
/* O programa de som em C (native/src/magitek_spc.c) no lugar do processador de som do LakeSnes. O chip que gera as
 * ondas (DSP), os relogios e as portas continuam os do LakeSnes; o SPC700 fica parado. Um de cada vez. */
#include <stdbool.h>
#include "snes.h"
#include "magitek_spc.h"
/* `novo`: console recem-ligado. Senao o C espera o original chegar ao laco principal, e segue dali. */
void som_c_liga(Snes* s, bool novo);
void som_c_desliga(void);
/* Deixa o processador de som parado onde o original estaria, para guardar o estado. false: no meio de um envio. */
bool som_c_prepara_estado(void);
/* O programa, para quem quer ouvir os avisos ou calar a musica; NULL enquanto o som nao e do C. */
MgSpc* som_c(void);
/* Quem recebe os avisos de musica e efeito (magitek_spc.h); vale tambem para as proximas ligadas. */
void som_c_ouve(MgSpcTell tell, void* user);
#endif
