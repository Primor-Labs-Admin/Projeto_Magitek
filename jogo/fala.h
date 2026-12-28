/* Distribui uma fala do jogo pela caixa da Esper Glass: junta as quebras feitas para a janela original, escolhe o
 * tamanho da letra e centraliza. Conta com a pagina inteira, para nada se mexer enquanto as letras aparecem. */
#ifndef JOGO_FALA_H
#define JOGO_FALA_H
#include <stdbool.h>
#include <stdint.h>

#define FALA_OPCAO -2
typedef struct { char t[5]; int cru; } Sinal; /* a letra, ou: codigo de uma que so a ROM tem desenhada; FALA_OPCAO */
typedef struct {
  Sinal s[4][80];
  int n[4];
  bool dura[4];                 /* a linha comeca numa quebra escrita no texto, e nao por falta de espaco */
} Fala;

/* Na caixa x, y, larg, alt (so a parte de dentro). visto: quantas letras de cada linha ja apareceram.
 * maior: o maior tamanho de letra. escolha: a opcao com a mao, ou -1. */
void fala_desenha(const Fala* f, const int visto[4], float x, float y, float larg, float alt, int maior, float op, int escolha);
#endif
