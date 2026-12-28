/* Filtros leves da imagem do jogo: cores e contornos, feitos na imagem pequena (256 x 224) antes de ela ser ampliada.
 * As linhas e o brilho da TV sao de tela.c. Textos, molduras e retratos da Esper Glass nao passam por aqui. */
#ifndef JOGO_FILTRO_H
#define JOGO_FILTRO_H
#include <stdbool.h>
#include <stdint.h>

enum { F_NITIDO, F_SUAVE, F_CONTORNO, F_LINHAS, F_TUBO, N_FILTROS };
enum { C_ORIGINAIS, C_VIVAS, C_QUENTES, C_SUAVES, C_SEPIA, N_CORES };
extern int filtro_atual, cores_atual;
extern const char *const filtro_nome[N_FILTROS], *const cores_nome[N_CORES];

/* aplica as cores escolhidas (e a luz que as linhas tiram); d pode ser igual a o */
void filtro_cores(const uint32_t* o, uint32_t* d, int n);
/* Scale2x duas vezes: arredonda os degraus sem borrar. d tem 4l x 4a */
void filtro_contorno(const uint32_t* o, int l, int a, uint32_t* d);
bool filtro_muda_cores(void);     /* false: as cores saem como entraram */
void filtro_matriz(float m[9]);   /* a conta das cores, para placa.c */
#endif
