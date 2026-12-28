/* Uma tela e uma placa de som de mentira, para conferir jogo/ritmo.c. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../jogo/ritmo.h"

static int erros;
#define CONFERE(c, ...) do { if (!(c)) { erros++; printf(__VA_ARGS__); puts(""); } } while (0)
static double sorte(void) { return rand() / (double)RAND_MAX * 2 - 1; }

/* 60 segundos numa tela de hz, com o programa acordando ate `tremor` segundos antes ou depois da hora */
static void tela(double hz, double tremor, int minimo, int maximo, double folga) {
  double devido = 0, antes = 0;
  int total = 0, fora = 0, imagens = (int)(hz * 60);
  for (int i = 1; i <= imagens; i++) {
    double agora = i / hz + sorte() * tremor;
    int n = ritmo_quadros(&devido, agora - antes);
    antes = agora;
    total += n;
    if (i > 5 && (n < minimo || n > maximo)) fora++;
  }
  CONFERE(!fora, "%.2f Hz: %d de %d imagens com quadros repetidos ou pulados", hz, fora, imagens);
  double certo = QUADROS_POR_SEGUNDO * 60;
  CONFERE(fabs(total - certo) <= certo * folga, "%.2f Hz: %d quadros em um minuto, esperava %.0f", hz, total, certo);
}

/* placa que tira `puxa` amostras de cada vez; atrasa: um tranco de tantos segundos no meio */
static void som(double hz_tela, double hz_som, double atrasa, int puxa) {
  RitmoSom r = { 0 };
  double devido = 0, antes = 0, tocou = 0, desvio = 0;
  int fila = 0, secou = 0, maior = 0, calou = 0;
  for (int i = 1; i <= hz_tela * 120; i++) {
    double agora = i / hz_tela + 0.002 * sorte() + (i > hz_tela * 60 ? atrasa : 0);
    if (!calou) tocou = agora; else for (; tocou + puxa / hz_som <= agora; tocou += puxa / hz_som) { if (fila < puxa) { secou++; fila = 0; } else fila -= puxa; }
    int n = ritmo_quadros(&devido, agora - antes);
    antes = agora;
    for (int k = 0; k < n; k++) {
      int calado, quer = ritmo_som(&r, fila, n - 1 - k, &calado);
      if (calado) calou++;
      fila += quer + calado;
      if (quer > 1000 || quer < 700) erros++;
      if (i > hz_tela * 10) desvio = fmax(desvio, fabs(quer - TAXA / QUADROS_POR_SEGUNDO));
    }
    if (fila > maior) maior = fila;
  }
  int falhas = puxa > 2048 ? 4 : 0; /* ate a fila achar o tamanho dela */
  CONFERE(secou <= falhas + (atrasa > 0.05 ? 30 : 0), "som a %.0f, tela a %.0f, tranco de %.0f ms: secou %d vezes", hz_som, hz_tela, atrasa * 1000, secou);
  CONFERE(calou <= falhas + (atrasa > 0.05 ? 2 : 1), "som a %.0f: recomecou %d vezes", hz_som, calou);
  CONFERE(maior < SOM_MAIOR * 2, "som a %.0f: a fila chegou a %d", hz_som, maior);
  CONFERE(desvio <= 8, "som a %.0f: bloco %.1f amostras fora do tamanho", hz_som, desvio);
}

int main(void) {
  srand(6);
  tela(60, 0.004, 1, 1, 0.003);
  tela(59.94, 0.004, 1, 1, 0.004);
  tela(120, 0.001, 0, 1, 0.002);
  tela(144, 0.001, 0, 1, 0.002);
  tela(165, 0.001, 0, 1, 0.002);
  tela(240, 0.0005, 0, 1, 0.002);
  tela(30, 0.002, 2, 2, 0.005);
  double d = 0;
  CONFERE(ritmo_quadros(&d, 3) == 4 && ritmo_quadros(&d, 1 / 60.0) == 1, "depois de parada, a janela tenta recuperar");
  const double relogio[] = { 47900, 48000, 48100 };
  for (int i = 0; i < 3; i++) { som(60, relogio[i], 0, 512); som(60, relogio[i], 0.03, 512); som(60, relogio[i], 0.3, 512); som(144, relogio[i], 0, 1024); som(60, relogio[i], 0, 4096); }
  if (!erros) puts("ok");
  return erros != 0;
}
