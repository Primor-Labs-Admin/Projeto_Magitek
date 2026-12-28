/* Confere o jogo em C do programa (jogo/motor_c.c) com a ROM no emulador LakeSnes, que so esta aqui, para comparar.
 *   confere_motor ROM QUADROS ESTADO.state...
 * Para cada estado: (1) roda no emulador ate o C poder entrar e, dali, os dois lado a lado com os mesmos botoes, comparando
 * a WRAM e a imagem a cada quadro; (2) copia o estado do C, abre no emulador e segue mais um pouco, comparando os dois de novo.
 * Os dois se separam com o tempo quando o original perde quadros, porque o C nao gasta tempo de processador.
 * Montar: make -C jogo build/confere_motor */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../jogo/motor_c.h"
#include "../../jogo/nucleo.h"
#include "snes.h"

static uint8_t* le(const char* c, int* n) {
  FILE* f = fopen(c, "rb");
  uint8_t* d = malloc(4 << 20);
  if (!f) { perror(c); exit(1); }
  *n = (int)fread(d, 1, 4 << 20, f);
  fclose(f);
  return d;
}
/* Fora da conta: a pilha, que o C nao usa; sobras da leitura do controle; e a medida do tempo livre de cada quadro. */
static bool conta(unsigned a) { return (a < 0x1300 || a >= 0x1600) && a != 5 && a != 7 && a != 9 && a != 0xd && (a < 0x630 || a > 0x632); }
static int difere(const Console* a, const Snes* b, unsigned* onde) {
  int n = 0;
  for (unsigned i = 0; i < 0x20000; i++) if (a->ram[i] != b->ram[i] && conta(i) && !n++) *onde = i;
  return n;
}
static uint32_t botoes(int q) { /* anda para os quatro lados, com um A de vez em quando */
  static const uint32_t lado[4] = { B_DIR, B_BAIXO, B_ESQ, B_CIMA };
  return q % 48 < 32 ? lado[q / 48 % 4] : q % 48 >= 44 ? B_A : 0;
}
/* o original chegou ao fim do quadro ainda trabalhando (carga de mapa, cena pesada): dali em diante o C esta adiantado */
static bool atrasou(const Snes* s) {
  uint32_t pc = (uint32_t)s->cpu->k << 16 | s->cpu->pc;
  return pc != 0xc00566 && pc != 0xc00568 && pc != 0xee049a && pc != 0xee049c && pc != 0xee0238 && pc != 0xee023b;
}
static void quadro_emulado(Snes* e, uint32_t b) {
  for (int k = 0; k < 12; k++) snes_setButtonState(e, 1, k, b >> k & 1);
  snes_runFrame(e);
}
static long pontos, trocados;
/* a imagem do ultimo quadro, ponto a ponto */
static void compara_imagem(const Console* c, Snes* e) {
  static uint8_t px[512 * 480 * 4];
  snes_setPixels(e, px);
  for (int y = 0; y < TELA_A; y++) for (int x = 0; x < TELA_L; x++) {
    const uint8_t* o = &px[((16 + y * 2) * 512 + 2 * x) * 4];
    pontos++;
    trocados += (c->imagem[y][x] & 0xffffff) != ((uint32_t)o[2] << 16 | (uint32_t)o[1] << 8 | o[0]);
  }
}
/* O primeiro quadro diferente; -1 se nenhum, -2 se o original atrasou antes de haver diferenca. */
static int juntos(Console* c, Snes* e, int n, int q0, unsigned* onde, int* quantos, int* q) {
  for (*q = 0; *q < n; ++*q) {
    uint32_t b = botoes(q0 + *q);
    nucleo_quadro(c, b); quadro_emulado(e, b);
    if (atrasou(e)) return -2;
    if ((*quantos = difere(c, e, onde))) return *q;
    compara_imagem(c, e);
  }
  return -1;
}
int main(int n, char** a) {
  if (n < 4) return 2;
  int t, total = atoi(a[2]), iguais = 0, voltas = 0, entrou = 0, diferentes = 0;
  uint8_t* rom = le(a[1], &t);
  static uint8_t estado[1 << 20];
  Console* c = nucleo_cria(rom, (size_t)t);
  Snes* e = snes_init();
  if (!c || !snes_loadRom(e, rom, t)) return 1;
  for (int i = 3; i < n; i++) {
    uint8_t* d = le(a[i], &t);
    unsigned onde = 0; int quantos = 0, q = 0;
    long antes = trocados;
    motor_c_desliga(c);
    if (!snes_loadState(e, d, t)) { printf("%s: nao abre\n", a[i]); free(d); continue; }
    free(d);
    for (;; q++) {
      t = snes_saveState(e, estado);
      if (!nucleo_carrega_estado(c, estado, t)) { printf("%s: o estado do emulador nao abre\n", a[i]); return 1; }
      if (motor_c_assume(c, rom) || q == 600) break;
      quadro_emulado(e, 0);
    }
    printf("%s: modulo %02x mapa %d ", a[i], c->ram[0x1503], c->ram[0x1f64] | (c->ram[0x1f65] & 3) << 8);
    if (!motor_c_dono(c)) { printf("o C nao entrou em %d quadros\n", q); continue; }
    entrou++;
    int r = juntos(c, e, total, 0, &onde, &quantos, &q);
    if (r < 0) { iguais++; printf(r == -1 ? "igual em %d quadros" : "igual em %d quadros, ate o original atrasar", q); } else diferentes++, printf("difere no quadro %d: %d bytes, desde %05x", r, quantos, onde);
    for (q = 0; q < 600 && !motor_c_descansa(c); q++) nucleo_quadro(c, 0);
    d = motor_c_descansa(c) ? nucleo_salva_estado(c, &t) : NULL;
    if (!d) { printf("; sem lugar para guardar em %d quadros\n", q); continue; }
    if (!snes_loadState(e, d, t)) { printf("; o estado do C nao abre\n"); return 1; }
    free(d);
    r = juntos(c, e, 60, 1000, &onde, &quantos, &q);
    if (r < 0) { voltas++; printf("; de volta ao emulador, igual em %d", q); } else diferentes++, printf("; na volta ao emulador difere no quadro %d: %d bytes, desde %05x", r, quantos, onde);
    if (trocados != antes) printf("; %ld pontos da imagem diferentes", trocados - antes);
    puts("");
    fflush(stdout);
  }
  printf("%d estados, o C entrou em %d, iguais ate o fim %d, volta igual %d; %ld pontos de imagem, %ld diferentes\n", n - 3, entrou, iguais, voltas, pontos, trocados);
  return diferentes != 0; /* a imagem so se informa: a janela de conversa do C abre um quadro antes da do original, que se atrasa */
}
