/* Filtros feitos pela placa de video, com shaders, no meio do desenho do SDL. So com o OpenGL do SDL (o normal no Linux);
 * sem ele, placa_inicia devolve false e filtro.c faz as mesmas contas no processador. */
#ifndef JOGO_PLACA_H
#define JOGO_PLACA_H
#include <SDL.h>
#include <stdbool.h>

enum { S_CORES, S_CONTORNO, N_SOMBRAS };
bool placa_inicia(SDL_Renderer* r);
/* Desenha o pedaco `o` de `de` na textura alvo inteira ou no pedaco `d` dela. */
void placa_passa(int qual, SDL_Texture* de, const SDL_Rect* o, SDL_Texture* para, const SDL_Rect* d);
const char* placa_nome(SDL_Renderer* r); /* o que o OpenGL diz de si; NULL sem ele */
#endif
