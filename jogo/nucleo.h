/* Uma copia do jogo andando, e o que a interface precisa dela. */
#ifndef JOGO_NUCLEO_H
#define JOGO_NUCLEO_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "console.h"

/* mesma ordem de bits de tools/bancada_replay.py */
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
#define BEIRA 88      /* colunas a mais de cada lado */
#define COMP_L (TELA_L + 2 * BEIRA)
extern bool nucleo_quer_arena, nucleo_so_cenario;
extern bool nucleo_sem_mao; /* a arena sai sem o cursor em forma de mao */
#define MAO 0x0e0 /* bloco dele */
extern uint32_t nucleo_arena[TELA_A][COMP_L];
extern uint32_t nucleo_chao[TELA_A][COMP_L]; /* so o cenario, nas ultimas CHAO_A linhas */
/* tela larga: a equipe vai para um lado e os inimigos para o outro, ate nucleo_afasta colunas alem do lugar original */
extern int nucleo_afasta;
extern int nucleo_margem; /* colunas a vista de cada lado da arena */
extern int nucleo_desvio[128]; /* quanto cada sprite andou */
extern int nucleo_lugar[10];   /* quanto andou cada um: 0 a 3 a equipe, 4 a 9 os inimigos */
typedef struct { uint16_t mapa[3], h[3], v[3]; bool largo[3], alto[3], menu, apagada; } Linha;
extern Linha nucleo_linha[TELA_A + 1]; /* registradores vistos em cada linha, de 1 a 224 */
typedef struct { int x, y, l, a; } Aviso; /* em celulas de 8 pixels; l = 0 se nao ha */
Aviso nucleo_aviso(const Video* v);

/* campo: as linhas que a janela de texto cobre, desenhadas como o cenario seria sem ela */
extern bool nucleo_quer_cena;
extern bool nucleo_cena_tem[TELA_A];
extern uint32_t nucleo_cena[TELA_A][TELA_L];

Console* nucleo_cria(const uint8_t* rom, size_t n);      /* n: 3 MB, sem cabecalho */
void nucleo_solta(Console* c);                          /* o motor, se ha, tambem; NULL nao faz nada */
int nucleo_quadro(Console* c, uint32_t botoes);         /* devolve o maior brilho do quadro, 0 (apagado) a 15 */
extern int nucleo_brilho;
extern bool nucleo_sem_imagem; /* os quadros andam sem desenhar: para refazer depressa um pedaco da partida */
void nucleo_imagem(const Console* c, uint32_t* argb);   /* TELA_L x TELA_A */
bool nucleo_carrega_estado(Console* c, const uint8_t* d, int n); /* so o estado do console; quem tem motor abre por motor_c_abre */
uint8_t* nucleo_salva_estado(Console* c, int* n);       /* devolve memoria de malloc; NULL se nao da para guardar aqui */
/* imagem.c, chamadas pelo nucleo */
void imagem_prepara(const Console* c);                  /* antes de cada quadro */
void imagem_linha(Console* c, int linha);               /* de 1 a TELA_A */
uint32_t crc32_de(const uint8_t* d, size_t n);
#endif
