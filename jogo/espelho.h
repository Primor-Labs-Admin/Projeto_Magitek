/* Uma copia do programa de som e do chip que anda sozinha, em outro nucleo do processador. O jogo fica com o som dele,
 * calado e exato, porque os pontos guardados dependem disso; a copia recebe os mesmos pedidos, com a hora de cada um, e
 * e ela que se ouve. Se o jogo parar um instante, a copia segue tocando; os pedidos atrasados entram assim que chegam.
 * Aqui so ha contas, sem SDL nem travas: quem usa (linha.c) cuida de passar as coisas de um nucleo ao outro. */
#ifndef JOGO_ESPELHO_H
#define JOGO_ESPELHO_H
#include "som_c.h"

/* tipo: 0 a 3, a porta em que o jogo escreveu v; CALOU: que vozes calar (1 musica, 2 efeitos, 4 fixos); FIM_DO_QUADRO.
 * quando: o ciclo do chip. pegou: quantos pedidos o programa de som do jogo ja tinha atendido; a copia so ve este depois
 * de atender os mesmos, para nenhum passar por cima de outro quando ela esta fora da hora. */
enum { CALOU = 4, FIM_DO_QUADRO };
typedef struct { uint64_t quando; uint32_t pegou; uint8_t tipo, v; } Recado;
typedef struct { Recado* r; int n, cabe; } Recados;
bool recados_junta(Recados* a, const Recados* b); /* poe b no fim de a */

/* ---- do lado do jogo ---- */
typedef struct { Console* jogo; Recados novos; uint64_t hora; uint32_t pegou; bool refaz; } Caderno; /* refaz: a copia tem de ser tirada de novo */
void caderno_liga(Caderno* c, Console* jogo); /* anota o que este jogo pede; NULL: para */
void caderno_cala(Caderno* c, int quais);
void caderno_quadro(Caderno* c);              /* fim de um ou mais quadros */

/* ---- do lado do som ---- */
typedef struct {
  SomCopia som;
  bool vale, pede;       /* pede: perdeu-se do jogo, e quer uma copia nova */
  Recados fila; int em;
  uint64_t jogo;         /* ate onde o jogo ja foi, na hora da copia */
  uint64_t desvio;       /* o tempo que o jogo ficou parado e a copia nao */
  double devido, media;
  bool esperando;        /* copia nova: deixa o jogo tomar a dianteira */
  int sobrando;
} Espelho;
bool espelho_troca(Espelho* e, const SomCopia* nova);
void espelho_recebe(Espelho* e, const Recados* r, uint64_t jogo);
/* O som de um quadro, em n amostras estereo. false: nada a tocar (acabou de trocar, ou o jogo parou ha tempo demais). */
bool espelho_som(Espelho* e, int16_t* a, int n);
void espelho_solta(Espelho* e);
#endif
