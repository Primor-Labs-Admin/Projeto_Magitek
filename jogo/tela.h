/* Desenho da interface: texto, vidro fosco, molduras e icones. Unidades: a tela tem sempre 720 de altura. */
#ifndef JOGO_TELA_H
#define JOGO_TELA_H
#include "largo.h"
#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

typedef uint32_t Cor; /* 0xAARRGGBB */
enum { TITULO, CORPO, FORTE };
enum { ESQUERDA, CENTRO, DIREITA };

#define LATAO 0xffc9a25eu
#define COBRE 0xff9a6a44u
#define CREME 0xfff3ead6u
#define SUAVE 0xffc8c4d6u
#define APAGADO 0xff8e8ba2u
#define COR_PV 0xff7fcf9au
#define COR_PM 0xff7f9df0u
#define COR_BAIXO 0xffe8a04cu
#define COR_RUIM 0xffe0705cu

/* arquivo dentro do programa, para ele ser um so */
#ifdef _WIN32
#define SECAO_FIXA ".section .rdata,\"dr\"\n"
#define SECAO_VOLTA ".text\n"
#else
#define SECAO_FIXA ".section .rodata\n"
#define SECAO_VOLTA ".previous\n"
#endif
#define EMBUTE(nome, arquivo) __asm__(SECAO_FIXA ".global " #nome "\n.balign 16\n" #nome ":\n.incbin \"" arquivo "\"\n.global " #nome "_fim\n" #nome "_fim:\n.byte 0\n" SECAO_VOLTA); \
  extern const uint8_t nome[], nome##_fim[];

extern float tela_l; /* largura atual, em unidades (1280 numa tela 16:9) */

bool tela_inicia(SDL_Renderer* r, bool sempre_na_placa); /* sempre_na_placa: nos testes, mesmo sem placa de verdade */
const char* tela_placa(bool* de_verdade);   /* o nome de quem desenha; de_verdade = false: e o processador */
bool tela_na_placa(void);                  /* ha placa de video para os efeitos */
SDL_Renderer* tela_quem_desenha(void);
float tela_por_unidade(void);              /* pixels por unidade */
void tela_comeca(void);                    /* a cada quadro, antes de desenhar */
Cor alfa(Cor c, float a);
void caixa(float x, float y, float l, float a, Cor c);
void degrade(float x, float y, float l, float a, Cor de, Cor ate, bool horizontal);
float texto_largura(int fonte, float corpo, const char* s);
/* y e o topo da linha; devolve a largura */
float escreve(int fonte, float corpo, float x, float y, int alinha, Cor c, const char* s);
void escreve_quebrado(int fonte, float corpo, float x, float y, float larg, Cor c, const char* s);
void barra(float x, float y, float l, float a, float parte, Cor c);
void anel(float cx, float cy, float raio, float parte, Cor c);
void icone(const char* desenho, float x, float y, float lado, Cor c);
void painel(float x, float y, float l, float a, float opaco); /* vidro + moldura de latao */
void painel_nobre(float x, float y, float l, float a, float opaco); /* o mesmo vidro na moldura grande; x, y, l, a sao das chapas dos cantos, e a coroa sobe 53 acima e o pe desce 33 */
void cristal(float cx, float y, float opaco);  /* o emblema, com 300 de altura */
float emblema(float cx, float y, float l, float opaco); /* a placa do titulo; devolve a altura */
void icone_menu(int n, float x, float y, float opaco);  /* 34 x 34, na ordem de arte/icones.png */
enum { L_TEXTO, L_LOJA, L_COMANDO, L_CARTAO, L_MEDIDOR, N_LATOES };
/* vidro + moldura fina de latao; x, y, l, a sao da linha do vidro, e a moldura passa um pouco dela. centro: onde fica o
 * enfeite do meio (no cartao, a divisa do retrato), ou -1 para o meio mesmo. O medidor tem altura fixa: 20. */
void latao(int qual, float x, float y, float l, float a, float centro, float opaco);
enum { P_MAO, P_SETA, P_MOEDA, P_ESPADA, P_ESCUDO, P_POCAO, N_PECAS }; /* a ordem de arte/pecas.png */
void peca(int n, float x, float y, float lado, float opaco);
void mao(float x, float y, float lado, float opaco); /* o cursor: x, y e onde ele aponta */
void mao_esquerda(float x, float y, float lado, float opaco); /* o mesmo, com o dedo para a esquerda */
bool pintura_desenha(float desfoque);         /* o fundo do menu inicial, com luzes e neve; serve de mundo para os paineis */
void tela_vidro(uint32_t rgb);                /* cor dos paineis; 0 = a de fabrica */
void tela_esquece_retratos(void);             /* a ROM mudou */
void moldura(float x, float y, float l, float a, float opaco);

/* mundo: recebe a imagem do jogo e desenha */
void mundo_desloca(float dx);                 /* o jogo fora do meio da tela; vale ate mudar */
void mundo_atualiza(const Quadro* q);        /* com lados, a imagem vai ate onde eles alcancam */
/* atras de um menu, no lugar das duas: mundo_repete reaproveita o que mundo_guarda desenhou, enquanto servir; false: refazer */
bool mundo_repete(float desfoque);
void mundo_guarda(const Quadro* q, float desfoque);
void mundo_desenha(float desfoque, bool inteiro); /* desfoque 0 = jogo normal, 1 = fundo de menu; inteiro = sem cortar os lados */
void imagem_original(const uint32_t* argb, float x, float y, float l, float a, float opaco);
/* batalha: a arena inteira, com a paisagem continuada ate as bordas da tela */
void arena_atualiza(void);
void arena_desenha(void);
float arena_escala(void);
float arena_x(float x);                    /* ponto da imagem do jogo (256x224) -> tela */
float arena_y(float y);
void recorte_original(const uint32_t* argb, SDL_Rect o, float x, float y, float l, float a, float opaco);
/* o rosto pintado, ou o da ROM para quem ainda nao tem pintura */
void retrato_desenha(int n, float x, float y, float lado, float opaco);
bool retrato_pintado(int n);
void rosto_desenha(int n, float x, float y, float l, float a, float opaco); /* so o pintado, cortado para encher a area */
#endif
