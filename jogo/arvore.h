/* Leitura do mod "Evolucao dos espers" (jogo/mods/evolucao_espers): o progresso vem da memoria do jogo, e as arvores, da
 * tabela que o mod poe na ROM em C3:F800. Quem aplica as regras e o codigo do mod; aqui so se le. Formato: docs/MODS.md. */
#ifndef JOGO_ARVORE_H
#define JOGO_ARVORE_H
#include <stdbool.h>
#include <stddef.h>
#define ARVORE_MESTRE 5
bool arvore_ligada(void);                 /* o mod esta na partida? */
bool arvore_tem(int esper);               /* ligada, e este esper tem arvore */
int arvore_pontos(int esper);
int arvore_degrau(int nivel);             /* pontos para chegar ao nivel, de 1 a 5 */
int arvore_nivel(int esper);              /* 1 a 5 */
int arvore_escolha(int esper, int nivel); /* niveis 2 a 4: 0 ou 1 */
/* casa 0 = nivel 1; 1 e 2 = nivel 2; 3 e 4 = nivel 3; 5 e 6 = nivel 4; 7 = Mestre */
const char* arvore_casa(int esper, int casa);
bool esper_da(int esper, int tipo);       /* da este bonus agora? tipos de tipo_bonus(); 0 = qualquer esper */
bool arvore_subiu(char* s, size_t n);     /* depois de cada quadro: a frase, quando um esper sobe de nivel numa luta */
#endif
