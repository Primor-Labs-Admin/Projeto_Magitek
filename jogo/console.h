/* A maquina em que o jogo em C roda: memorias, video, chip de som, copias em bloco e o relogio que varre a tela. Nao ha
 * processador: quem escreve nos registradores e o motor (motor_c.c e som_c.c). So tem o que o Final Fantasy VI usa. */
#ifndef JOGO_CONSOLE_H
#define JOGO_CONSOLE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "chip_som.h"
#include "video.h"

#define ROM_BYTES (3 << 20)
#define SAVE_BYTES 8192
#define PRIMEIRA_APAGADA 225 /* linha em que a tela apaga e o jogo prepara o quadro seguinte */

/* Um canal de copia. Serve para blocos de uma vez ou para um pouco a cada linha, lido de uma tabela. */
typedef struct {
  uint8_t destino, banco, banco_dados, conta, modo, sobra;
  uint16_t de, tamanho, tabela;     /* na copia por linha com ponteiros, tamanho e onde estao os dados */
  bool fixo, volta, ponteiros, ao_contrario, bit_solto;
  bool copia, por_linha;            /* pedidos em aberto */
  bool manda, acabou;               /* da copia por linha */
} Canal;

/* Onde os dois processadores do original estariam. So existe nos arquivos de estado, para que abram nele tambem. */
typedef struct { uint8_t banco; uint16_t pc, pilha; bool espera_quadro; uint16_t som_pc; uint8_t som_pilha, som_a, som_x; } Lugar_Original;

typedef struct Console Console;
struct Console {
  Video video;
  ChipSom som;
  uint8_t ram[0x20000], save[SAVE_BYTES];
  uint8_t* rom;
  uint32_t ram_em;                  /* a porta $2180 */
  Canal canal[8];
  uint8_t copia;                    /* 0 nada, 1 pedida, 2 comeca agora */
  bool pede_tabelas, pede_linha;
  uint16_t x, linha;                /* o ponto que esta sendo varrido: 1364 ciclos por linha, 262 linhas */
  uint32_t proximo;                 /* x em que algo acontece */
  uint64_t ciclos;
  uint32_t quadros;
  bool apagando, quadro_par;
  uint8_t avisos;                   /* o ultimo $4200 */
  uint16_t para_x, para_linha; bool parou; /* a interrupcao numa linha */
  bool rapido;
  uint16_t botoes, controle, lendo; /* controle: os botoes como o jogo os ve, lidos no comeco do apagar */
  Lugar_Original original;
  uint32_t imagem[TELA_A][TELA_L];
  void (*desenha)(Console* c, int linha);
  /* o programa de som: faz um pouco e diz quantos ciclos levou */
  unsigned (*programa_som)(void* quem); void* quem_som;
  void (*ouve_porta)(void* quem, unsigned qual, uint8_t v); void* quem_porta; /* o que o jogo pede ao som, para quem quer saber */
};

Console* console_cria(const uint8_t* rom, size_t n);
void console_solta(Console* c);
void console_liga(Console* c);                     /* desliga e liga; o save e a ROM ficam */
void console_passa(Console* c);                    /* um pedacinho de tempo, com as copias que estiverem pedidas */
void console_escreve(Console* c, uint16_t reg, uint8_t v);
uint8_t console_porta(Console* c, unsigned qual);  /* a resposta do programa de som */
/* O arquivo de estado tem a arrumacao do LakeSnes, versao 2, para os pontos antigos continuarem abrindo. */
size_t console_guarda(Console* c, uint8_t* d);     /* devolve o tamanho; d pode ser NULL */
bool console_abre(Console* c, const uint8_t* d, size_t n); /* false: nao e um estado deste jogo, e nada mudou */
#endif
