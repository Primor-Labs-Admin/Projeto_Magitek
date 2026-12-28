/* O chip que faz as ondas do som: 8 vozes, eco, ruido e tres relogios. Quem escreve nele e o programa de som em C
 * (native/src/magitek_spc.c), pelos registradores $F0 a $FF; os instrumentos sao os da ROM, na memoria de som. */
#ifndef JOGO_CHIP_SOM_H
#define JOGO_CHIP_SOM_H
#include <stdbool.h>
#include <stdint.h>

#define CHIP_GUARDADAS 2048 /* amostras prontas que cabem na fila, a 32 kHz */

enum { SUBINDO, CAINDO, SEGURANDO, SOLTANDO }; /* volume de uma nota */
typedef struct {
  uint16_t passo, posicao;          /* quanto anda por amostra, e onde esta, em 1/4096 de amostra */
  int16_t pronta[12]; uint8_t onde; /* ultimas amostras abertas, em roda */
  uint8_t instrumento, cabeca, no_bloco;
  uint16_t bloco;                   /* cada bloco tem 9 bytes: a cabeca e 16 amostras de 4 bits */
  bool modula, ruido, eco, liga, desliga;
  uint8_t espera;                   /* amostras ate a nota comecar */
  uint8_t fase, ritmo[4];           /* subir, cair, segurar, ganho */
  uint8_t patamar, patamar_ganho, modo;
  bool por_ganho, direto;
  uint16_t fixo, bruto, volume;
  int8_t lado[2];
  int16_t saida;
} Voz;

typedef struct { uint8_t falta, conta, alvo, batidas; bool ligado; } Relogio;

typedef struct {
  uint8_t ram[0x10000];
  uint8_t reg[128], qual;           /* registradores das ondas ($F2 escolhe, $F3 le e escreve) */
  uint8_t entra[6], sai[4];         /* portas de conversa com o jogo; duas de entrada sao so memoria */
  bool rom_inicial;
  Relogio relogio[3];
  uint64_t ciclo;                   /* 1.025.280 por segundo; uma amostra a cada 32 */
  Voz voz[8];
  uint16_t conta;                   /* de 30719 a 0: marca o passo dos volumes e do ruido */
  uint16_t instrumentos;
  bool par, mudo, parado;
  int8_t geral[2];
  int16_t mistura[2], para_eco[2], ruido;
  uint8_t ritmo_ruido;
  bool eco_escreve;
  int8_t eco_geral[2], eco_volta, filtro[8];
  uint16_t eco_onde, eco_pedido, eco_tamanho, eco_em;
  uint8_t filtro_em;
  int16_t filtro_antes[2][8];
  int16_t fila[CHIP_GUARDADAS][2];
  uint16_t fila_em, fila_quadro;    /* onde vai entrar a proxima; onde acabou o ultimo quadro */
  uint32_t novas;                   /* desde a ultima entrega */
} ChipSom;

void chip_liga(ChipSom* c);
void chip_anda(ChipSom* c, unsigned ciclos);
uint8_t chip_le(ChipSom* c, uint16_t onde);
void chip_escreve(ChipSom* c, uint16_t onde, uint8_t v);
void chip_registrador(ChipSom* c, uint8_t qual, uint8_t v); /* 0 a 127 */
void chip_quadro(ChipSom* c);                      /* fim de um quadro da imagem */
void chip_entrega(ChipSom* c, int16_t* d, int n);  /* o som novo, estendido ou encurtado para n amostras estereo */
#endif
