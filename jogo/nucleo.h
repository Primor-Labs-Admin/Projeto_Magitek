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
extern bool nucleo_sem_creditos; /* na abertura, os nomes no ceu sao a camada 2 */

/* batalha: a arena sem as janelas do jogo, na largura inteira */
#define ARENA_Y 7      /* linhas puladas em cima */
#define ARENA_A 144
#define CHAO_A 60
#define BEIRA 64
extern bool nucleo_quer_arena;
extern bool nucleo_sem_mao; /* a arena sai sem o cursor em forma de mao */
#define MAO 0x0e0 /* bloco dele */
extern uint32_t nucleo_arena[TELA_A][TELA_L];
extern uint32_t nucleo_chao[TELA_A][TELA_L]; /* so o cenario: BEIRA colunas de cada lado e as ultimas CHAO_A linhas */
extern uint32_t nucleo_beira[TELA_A][2 * BEIRA]; /* sprites que passam da borda, BEIRA colunas a esquerda e BEIRA a direita; 0 = nada */
typedef struct { uint16_t mapa[3], h[3], v[3]; bool largo[3], alto[3], menu, apagada; } Linha;
extern Linha nucleo_linha[TELA_A + 1]; /* registradores vistos em cada linha, de 1 a 224 */
typedef struct { int x, y, l, a; } Aviso; /* em celulas de 8 pixels; l = 0 se nao ha */
Aviso nucleo_aviso(const Ppu* ppu);

/* campo: as linhas que a janela de texto cobre, desenhadas como o cenario seria sem ela */
extern bool nucleo_quer_cena;
extern bool nucleo_cena_tem[TELA_A];
extern uint32_t nucleo_cena[TELA_A][TELA_L];

Snes* nucleo_cria(const uint8_t* rom, size_t n);
int nucleo_quadro(Snes* s, uint32_t botoes); /* devolve o maior brilho do quadro, 0 (apagado) a 15 */
extern int nucleo_brilho;
void nucleo_prepara_ppu(const Snes* s);                  /* a tela larga olha a memoria antes de cada quadro */
void nucleo_imagem(Snes* s, uint32_t* argb);            /* TELA_L x TELA_A */
bool nucleo_carrega_estado(Snes* s, uint8_t* d, int n); /* corrige a tabela de tempos, que o estado nao guarda */
uint8_t* nucleo_salva_estado(Snes* s, int* n);          /* devolve memoria de malloc; NULL onde o motor em C nao pode parar */
uint32_t crc32_de(const uint8_t* d, size_t n);
#endif
