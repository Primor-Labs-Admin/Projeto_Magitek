/* O video do jogo: as memorias, os registradores de $2100 a $2133 e o desenho de cada linha. Tem so o que o Final Fantasy
 * VI usa: os modos 1 (campo, luta, menus), 2 (ceu inclinado no voo, caca-niqueis) e 7 (mapa-mundi, abertura). O desenho
 * aceita qualquer faixa de colunas, e nao so de 0 a 255: e assim que a tela larga e a arena da luta saem daqui tambem. */
#ifndef JOGO_VIDEO_H
#define JOGO_VIDEO_H
#include <stdbool.h>
#include <stdint.h>

#define TELA_L 256
#define TELA_A 224
#define FAIXA_L 432 /* a maior faixa que se pode pedir */

typedef struct { uint16_t h, v, mapa, letras; bool largo, alto, grande, mosaico; } Fundo; /* largo, alto: mapa de 512 pontos; grande: blocos de 16 */

/* camadas: 0 a 2 fundos, 4 figuras, 5 a cor de tras. Nas mascaras, o bit da camada. */
enum { C_FIGURAS = 4, C_ATRAS = 5, C_FIGURAS_SEM_SOMA = 6 };

typedef struct {
  uint16_t vram[0x8000], cores[256];
  uint16_t lista[256]; uint8_t lista_alta[32]; /* 128 figuras: lugar e bloco; o nono bit do x e o tamanho */
  /* tudo daqui em diante e configuracao: copiar de volta desfaz qualquer experiencia com o desenho */
  uint16_t vram_em, vram_passo; uint8_t vram_dobra; bool vram_no_alto; uint16_t vram_lida;
  uint8_t cor_em, cor_antes; bool cor_segunda;
  uint8_t lista_em, lista_pedida, lista_antes; bool lista_no_fim, lista_no_fim_pedida, lista_segunda, lista_gira;
  uint8_t tamanho; uint16_t figuras[2];
  Fundo fundo[4]; uint8_t rolagem_antes[2];
  uint8_t modo; bool terceira_na_frente;
  uint8_t mosaico, mosaico_linha;
  uint8_t tela, outra, corta_tela, corta_outra; /* mascaras: quem aparece em cada tela, e quem as janelas cortam */
  uint8_t corte[6], logica[6];                  /* janelas de cada camada; 5: a da soma de cores. Bits: 1 inverte a 1a, 2 liga, 4 inverte a 2a, 8 liga */
  uint8_t janela[4];                            /* esquerda e direita da 1a e da 2a */
  uint8_t apaga, nao_soma;                      /* 0 nunca, 1 fora da janela, 2 dentro, 3 sempre */
  bool soma_tela, tira, meia; uint8_t soma; uint8_t cor_fixa[3];
  int16_t giro[8]; uint8_t giro_antes;          /* modo 7: a, b, c, d, centro, rolagem */
  bool giro_grande, giro_enche, giro_h, giro_v;
  bool apagado; uint8_t brilho;
  uint8_t extra[2];                             /* $2133 e o bit das cores diretas: o jogo nunca os usa, e os estados os guardam */
} Video;

void video_liga(Video* v);
/* linha: a que esta passando; livre: a memoria de video aceita escrita (tela apagada ou entre dois quadros) */
void video_escreve(Video* v, uint8_t reg, uint8_t valor, int linha, bool livre);
uint8_t video_le(Video* v, uint8_t reg); /* so $2139 a $213B: a memoria de video e as cores de volta */
void video_apaga(Video* v);           /* comeca o intervalo entre dois quadros */

/* ---- o desenho ---- */
/* uma camada numa linha: cor (0 = nada) e prioridade de cada coluna */
typedef struct { uint16_t cor[FAIXA_L]; uint8_t prio[FAIXA_L]; } Faixa;
/* De onde vem o bloco de um ponto do fundo quando nao e do mapa da memoria de video. */
typedef uint16_t (*DeOnde)(const void* quem, int camada, int x, int y);

int video_bits(const Video* v, int camada);   /* bits por ponto da camada neste modo; 0 se ela nao existe nele */
uint16_t video_bloco(const Video* v, const Fundo* f, int x, int y); /* o bloco de 8 x 8 no ponto (x, y) do mapa */
int video_lado(const Video* v, const uint8_t* alta, int i);         /* tamanho da figura i */
/* Colunas x0 a x0 + n - 1 da linha `y`. h e v: a rolagem, que pode ser maior que a do registrador. */
void video_fundo(const Video* v, int camada, int y, int x0, int n, int h, int rv, DeOnde de_onde, const void* quem, Faixa* s);
void video_giro(const Video* v, int y, int x0, int n, Faixa* s);
/* Uma figura, por cima do que ja esta na faixa. lista e alta: as do video ou outras. */
void video_figura(const Video* v, const uint16_t* lista, const uint8_t* alta, int desvio, int i, int y, int x0, int n, Faixa* s);
/* As cinco camadas viram cor. janela: como a do video, mas pode passar das 256 colunas. quem: que camada venceu; pode ser NULL. */
void video_mistura(const Video* v, const Faixa* camada, int x0, int n, const int janela[4], uint32_t* argb, uint8_t* quem);
/* A linha como o console a mostra, com os limites dele (32 figuras, 34 pedacos). */
void video_linha(const Video* v, int linha, uint32_t argb[TELA_L], uint8_t* quem);
#endif
