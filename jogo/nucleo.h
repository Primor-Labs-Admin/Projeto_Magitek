/* Nucleo do jogo: LakeSnes original (oracle/lakesnes) com o que a interface precisa. */
#ifndef JOGO_NUCLEO_H
#define JOGO_NUCLEO_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "snes.h"

#define TELA_L 256
#define TELA_A 224

/* mesma ordem de bits da Bancada FF6 e de tools/bancada_replay.py */
enum { B_B = 1, B_Y = 2, B_SELECT = 4, B_START = 8, B_CIMA = 16, B_BAIXO = 32, B_ESQ = 64, B_DIR = 128,
       B_A = 256, B_X = 512, B_L = 1024, B_R = 2048 };

/* camada que venceu em cada pixel (0 a 3 fundos, 4 e 6 sprites, 5 cor de fundo); so quando pedido */
extern uint8_t nucleo_camada[TELA_A][TELA_L];
extern bool nucleo_quer_camada;

Snes* nucleo_cria(const uint8_t* rom, size_t n);
int nucleo_quadro(Snes* s, uint32_t botoes); /* devolve o maior brilho do quadro, 0 (apagado) a 15 */
extern int nucleo_brilho;
void nucleo_imagem(Snes* s, uint32_t* argb);            /* TELA_L x TELA_A */
bool nucleo_carrega_estado(Snes* s, uint8_t* d, int n); /* corrige a tabela de tempos, que o estado nao guarda */
uint8_t* nucleo_salva_estado(Snes* s, int* n);          /* devolve memoria de malloc */
uint32_t crc32_de(const uint8_t* d, size_t n);
#endif
