/* Confere a copia do som que anda em outro nucleo (jogo/espelho.c), com a ROM e sem placa de som.
 *   confere_espelho ROM SEGUNDOS [ESTADO...]     sem ESTADO, desde que o console liga
 * 1. No passo certo, a copia toca exatamente o que o jogo tocaria.
 * 2. Com o jogo parando a toda hora, ela nunca se cala por mais tempo do que o combinado, e volta a atender os mesmos pedidos.
 * Os botoes mudam ao acaso, para haver musicas novas, efeitos e lutas. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "espelho.h"
#include "motor_c.h"
#include "nucleo.h"

static uint8_t* arquivo(const char* c, long* n) {
  FILE* f = fopen(c, "rb");
  if (!f) { fprintf(stderr, "%s nao abre\n", c); exit(2); }
  fseek(f, 0, SEEK_END); *n = ftell(f); rewind(f);
  uint8_t* d = malloc((size_t)*n);
  if (!d || fread(d, 1, (size_t)*n, f) != (size_t)*n) exit(2);
  fclose(f);
  return d;
}
static uint32_t semente;
static unsigned acaso(unsigned n) { semente ^= semente << 13; semente ^= semente >> 17; semente ^= semente << 5; return semente % n; }

static Console* jogo;
static Caderno caderno;
static Espelho espelho;
static int copias;
static void passa_adiante(void) {
  static SomCopia nova;
  caderno_quadro(&caderno);
  if (caderno.refaz || espelho.pede) { som_c_copia(jogo, &nova); espelho_troca(&espelho, &nova); caderno.refaz = false; copias++; }
  else espelho_recebe(&espelho, &caderno.novos, jogo->som.ciclo);
  caderno.novos.n = 0;
}
static uint32_t botoes(void) { static uint32_t b; if (!acaso(12)) b = acaso(3) ? 0 : 1u << acaso(12); return b; }

/* as amostras cruas do chip, pela ordem em que ele as fez */
typedef struct { int16_t (*a)[2]; size_t n; uint16_t em; } Fita;
static void grava(Fita* f, const ChipSom* c) { for (; f->em != c->fila_em; f->em++) memcpy(f->a[f->n++], c->fila[f->em % CHIP_GUARDADAS], 4); }

int main(int argc, char** argv) {
  long n;
  if (argc < 3) return 2;
  uint8_t* rom = arquivo(argv[1], &n);
  if (n % 1024 == 512) { rom += 512; n -= 512; }
  long quadros = atol(argv[2]) * 60;
  int erros = 0;
  size_t cabe = (size_t)(quadros + 100) * 560;
  Fita dele = { malloc(cabe * 4), 0, 0 }, nosso = { malloc(cabe * 4), 0, 0 };
  jogo = nucleo_cria(rom, (size_t)n);
  if (!jogo || !motor_c_liga(jogo, rom)) return 2;
  nucleo_sem_imagem = true;
  for (int k = argc > 3 ? 3 : 2; k < argc; k++) for (int prova = 0; prova < 2; prova++) {
    const char* nome = k == 2 ? "desde o comeco" : argv[k];
    int16_t a[900 * 2];
    if (k == 2) motor_c_liga(jogo, rom);
    else { uint8_t* d = arquivo(argv[k], &n); if (motor_c_abre(jogo, d, (int)n, NULL) < MOTOR_C_ABRIU) { printf("%s: nao abriu\n", nome); erros++; free(d); continue; } free(d); }
    semente = 12345; copias = 0;
    espelho.vale = false;
    caderno_liga(&caderno, jogo);
    passa_adiante();
    dele.n = nosso.n = 0; dele.em = jogo->som.fila_em; nosso.em = espelho.som.chip.fila_em;
    int parado = 0, calado = 0, pior = 0, paradas = 0, seguidos = 0;
    for (long q = 0; q < quadros; q++) {
      if (prova && !parado && !acaso(90)) { parado = 1 + (int)acaso(acaso(8) ? 12 : 25); paradas++; }
      /* depois de uma parada, o programa anda ate 4 quadros de uma vez */
      int vezes = 1;
      if (parado) { parado--; vezes = parado ? 0 : 4; }
      for (int i = 0; i < vezes; i++) { nucleo_quadro(jogo, botoes()); if (!prova) grava(&dele, &jogo->som); }
      if (vezes) passa_adiante();
      bool soa = espelho_som(&espelho, a, 800);
      if (soa) seguidos = 0; else { calado++; if (++seguidos > pior) pior = seguidos; }
      if (!prova) grava(&nosso, &espelho.som.chip);
    }
    if (!prova) {
      size_t m = dele.n < nosso.n ? dele.n : nosso.n, i = 0;
      while (i < m && !memcmp(dele.a[i], nosso.a[i], 4)) i++;
      bool certo = i == m && m > (size_t)quadros * 500 && copias == 1;
      printf("%s: %s, %zu amostras%s\n", nome, certo ? "igual" : "DIFERENTE", m, certo ? "" : " ate a diferenca:");
      if (!certo) { printf("  %zu iguais, %d copias\n", i, copias); erros++; }
    } else {
      const MgSpc* p = som_c(jogo);
      /* o jogo descansa um segundo, e a copia tem de ter atendido tudo, tocando a mesma musica */
      for (int i = 0; i < 90; i++) { nucleo_quadro(jogo, 0); passa_adiante(); espelho_som(&espelho, a, 800); }
      int d = (int)(p->taken - espelho.som.p.taken), m1 = mg_spc_now(p).song, m2 = mg_spc_now(&espelho.som.p).song;
      bool certo = pior <= 3 && copias <= 2 && abs(d) <= 2 && m1 == m2;
      printf("%s: %d paradas, %d quadros sem som (no maximo %d seguidos), %d copias, pedidos %d a menos, musica %d e %d%s\n",
        nome, paradas, calado, pior, copias, d, m1, m2, certo ? "" : "  ERRO");
      if (!certo) erros++;
    }
  }
  return erros != 0;
}
