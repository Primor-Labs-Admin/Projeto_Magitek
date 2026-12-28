#include "ritmo.h"
#include <math.h>

/* O quadro sai quando falta menos de meio para ele, e nao quando completa um inteiro: a tela de 60 Hz avisa sempre
 * perto de um inteiro, ora antes ora depois, e o corte ali faria repetir e pular quadros. O pouco que sobra de cada vez,
 * porque o console e 0,16% mais rapido que a tela, some aos poucos em vez de virar um quadro pulado a cada 10 segundos. */
int ritmo_quadros(double* devido, double passou) {
  *devido += passou * QUADROS_POR_SEGUNDO;
  if (*devido > 4) *devido = 4; /* a janela ficou parada: nao tentar recuperar */
  int n = (int)floor(*devido + 0.5);
  *devido -= n;
  if (n && *devido > 0) *devido *= 0.98;
  return n;
}

int ritmo_som(RitmoSom* r, int fila, int vem, int* calado) {
  const double quadro = TAXA / QUADROS_POR_SEGUNDO;
  *calado = 0;
  if (fila + vem * quadro < quadro / 2) {
    if (!r->alvo) r->alvo = SOM_ALVO;
    else if (!r->parou) {
      r->secou++;
      if (r->alvo < SOM_MAIOR) r->alvo += 800; /* nao foi o programa que atrasou: esta placa quer mais folga */
    }
    int falta = r->alvo - fila - (int)(vem * quadro);
    *calado = falta > 0 ? falta : 0;
    r->media = r->alvo;
    r->sobra = 0;
  }
  else r->media += (fila - r->media) * 0.05;
  r->parou = 0;
  /* os relogios da tela e do som nunca batem: ate 0,8% a mais ou a menos segura a fila no lugar */
  double acerta = (r->alvo - r->media) / 200;
  acerta = acerta < -6 ? -6 : acerta > 6 ? 6 : acerta;
  double quer = quadro + acerta + r->sobra;
  int n = (int)quer;
  r->sobra = quer - n;
  return n;
}
