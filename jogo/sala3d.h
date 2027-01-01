/* Dobra Viva: no modo Magitek, os mapas por onde se anda refeitos em 3D no Blender, com a luz ja gravada na textura.
 *
 * O jogo continua o mesmo: so o desenho muda. A camera e a posicao de cada pessoa saem da memoria dele; as pessoas sao os
 * desenhos originais, em pe dentro do cenario, e a profundidade decide quem cobre quem. As salas ficam na pasta "mapas3d":
 * mapa-NNN-nome.m3d (malha) e .png (textura), feitas por mapa_exporta.py. Precisa do OpenGL; sem ele, fica o original. */
#ifndef JOGO_SALA3D_H
#define JOGO_SALA3D_H
#include <stdbool.h>
#include "console.h"

void sala3d_prepara(const char* pasta);
/* no lugar de mundo_desenha; false: este lugar nao foi refeito */
bool sala3d_desenha(const Console* s);
#endif
