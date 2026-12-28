/* Confere os pontos guardados pelo motor em C (jogo/motor_c.c) em qualquer lugar do jogo.
 *   confere_ponto ROM QUADROS ESTADO.state...   (`-` no lugar de um estado: ligar o console)
 * Joga QUADROS a partir de cada estado, com botoes que andam, abrem o menu e lutam. De 97 em 97 quadros guarda um ponto,
 * abre noutra copia do jogo e compara a WRAM, o video e o som inteiros; depois os dois seguem 40 quadros e tem de continuar
 * iguais. Um save trocado no meio do caminho entra na conta. Montar: make -C jogo build/confere_ponto */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../../jogo/motor_c.h"
#include "../../jogo/nucleo.h"

static uint8_t* le(const char* c, int* n) {
  FILE* f = fopen(c, "rb");
  uint8_t* d = malloc(4 << 20);
  if (!f || !d) { perror(c); exit(1); }
  *n = (int)fread(d, 1, 4 << 20, f);
  fclose(f);
  return d;
}
static uint32_t botoes(int q) {
  static const uint32_t lado[4] = { B_DIR, B_BAIXO, B_ESQ, B_CIMA };
  int t = q % 900;
  if (t == 200) return B_X;
  if (t > 200 && t < 420) return t % 20 < 3 ? (t % 60 < 20 ? B_BAIXO : B_A) : 0;
  if (t >= 420 && t < 520) return t % 20 < 3 ? B_B : 0;
  return q % 48 < 32 ? lado[q / 48 % 4] : q % 48 >= 44 ? B_A : 0;
}
/* 15f0 a 15ff: a pilha do original, que so e escrita ao guardar e o C nunca le */
static const char* difere(const Snes* a, const Snes* b) {
  static char s[80];
  for (unsigned i = 0; i < 0x20000; i++) if (a->ram[i] != b->ram[i] && (i < 0x15f0 || i > 0x15ff)) { snprintf(s, sizeof s, "WRAM %05x", i); return s; }
  for (unsigned i = 0; i < 0x10000; i++) if (a->apu->ram[i] != b->apu->ram[i]) { snprintf(s, sizeof s, "som %04x", i); return s; }
  if (memcmp(a->ppu->vram, b->ppu->vram, sizeof a->ppu->vram)) return "video";
  if (memcmp(a->ppu->cgram, b->ppu->cgram, sizeof a->ppu->cgram)) return "cores";
  if (memcmp(a->cart->ram, b->cart->ram, 8192)) return "save";
  if (a->hPos != b->hPos || a->vPos != b->vPos) return "posicao na tela";
  if (memcmp(a->apu->dsp->ram, b->apu->dsp->ram, 128)) return "registradores do audio";
  return NULL;
}
int main(int n, char** a) {
  if (n < 4) return 2;
  int t, total = atoi(a[2]), erros = 0, pontos = 0, cheios = 0, fora = 0, maior = 0;
  uint8_t* rom = le(a[1], &t);
  Snes *c = nucleo_cria(rom, (size_t)t), *d = nucleo_cria(rom, (size_t)t);
  if (!c || !d) return 1;
  double pior = 0, gasto = 0; long refeitos = 0;
  for (int i = 3; i < n; i++) {
    motor_c_liga(c, rom); motor_c_liga(d, rom);
    if (strcmp(a[i], "-")) {
      uint8_t* e = le(a[i], &t);
      int r = motor_c_abre(c, e, t, NULL);
      free(e);
      if (r != MOTOR_C_ABRIU) { printf("%s: nao abre\n", a[i]); fora++; continue; }
    }
    for (int q = 0; q < total; q++) {
      nucleo_quadro(c, botoes(q));
      if (q == 250) { uint8_t s[8192]; memcpy(s, c->cart->ram, 8192); s[0x1ff0] ^= 0x55; motor_c_troca_save(c, s); }
      if (q % 97 != 96) continue;
      bool so = motor_c_descansa(c);
      uint8_t* p = nucleo_salva_estado(c, &t);
      if (!p) { printf("%s: nao guarda no quadro %d\n", a[i], q); erros++; break; }
      pontos++; cheios += !so;
      unsigned faltam;
      clock_t z = clock();
      int r = motor_c_abre(d, p, t, &faltam);
      int f0 = (int)faltam;
      while (r == MOTOR_C_ABRIU && faltam) r = motor_c_refaz(d, 50, &faltam);
      double s = (double)(clock() - z) / CLOCKS_PER_SEC;
      gasto += s; refeitos += f0;
      if (s > pior) pior = s;
      if (f0 > maior) maior = f0;
      free(p);
      const char* e = r == MOTOR_C_ABRIU ? difere(c, d) : "nao refez";
      int k = 0;
      for (; !e && k < 40; k++, q++) { nucleo_quadro(c, botoes(q + 1)); nucleo_quadro(d, botoes(q + 1)); e = difere(c, d); }
      if (e) { printf("%s: quadro %d, %s, %d refeitos, +%d: %s\n", a[i], q, so ? "descanso" : "no meio", f0, k, e); erros++; break; }
    }
    fflush(stdout);
  }
  printf("%d pontos iguais (%d no meio de algo), %d diferentes, %d estados que nao abrem; ate %d quadros refeitos, %.1f s; %.0f quadros/s\n",
    pontos - erros, cheios, erros, fora, maior, pior, gasto > 0 ? (double)refeitos / gasto : 0.0);
  return erros != 0;
}
