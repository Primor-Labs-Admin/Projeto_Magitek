/* Menu inicial do The Magitek Project, na interface Esper Glass.
 *
 * Atras dele fica a pintura do projeto ou, se o jogador preferir, a abertura do jogo dele: os Magitek andando na neve. Na primeira vez o programa chega ate
 * essa cena sozinho, com a tela escondida, e guarda o ponto na pasta de dados; depois abre direto nela. */
#ifndef JOGO_INICIO_H
#define JOGO_INICIO_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "largo.h"

typedef enum { I_NADA, I_JOGAR, I_PONTO, I_VOLTAR, I_SAIR, I_TELA_CHEIA, I_INTERFACE, I_GRAVAR, I_START, I_FUNDO, I_MUSICA, I_ORQUESTRA, I_MAGITEK, I_VOZES, I_VOZES_ANTES, I_FILTRO, I_FILTRO_ANTES, I_CORES, I_CORES_ANTES, I_LARGA, I_PASTA, I_RELER, I_MODS, I_IDIOMA, I_IDIOMA_ANTES, I_CHAMADO } Acao;

/* O que o menu mostra; quem muda e o programa principal, pela Acao devolvida. */
typedef struct { bool partida, ponto, cheia, moderna, gravar, pintura, musica, start, larga, orquestra, magitek; int vozes; const char* idioma; bool traduzido; } Situacao;

void inicio_prepara(const uint8_t* rom, size_t n, const char* pasta_dados);
void inicio_abre(void);
void inicio_fecha(void);              /* solta o nucleo da abertura; chamar antes de ligar o jogo */
/* Um quadro: anda com o cenario (menos com partida aberta, em que ele e a propria partida parada) e com o menu. */
Acao inicio_quadro(uint32_t botoes, const Situacao* s);
/* Adianta a abertura escondida por alguns milissegundos; false se nao ha nada para adiantar. */
bool inicio_adianta(unsigned ms);
bool inicio_som(int16_t* a, int n, int taxa, const Situacao* s); /* a musica do menu ou o som da abertura; false se nada toca */
void inicio_desenha(const Quadro* partida, const Situacao* s); /* partida = imagem do jogo parado, ou NULL */
void inicio_avisa(const char* s);
#endif
