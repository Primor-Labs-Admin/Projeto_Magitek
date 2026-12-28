#include "nucleo.h"
#include "motor_c.h"
#include <stdlib.h>
#include <string.h>

Console* nucleo_cria(const uint8_t* rom, size_t n) {
  Console* c = console_cria(rom, n);
  if (c) c->desenha = imagem_linha;
  return c;
}

void nucleo_solta(Console* c) {
  motor_c_desliga(c);
  console_solta(c);
}

int nucleo_quadro(Console* c, uint32_t botoes) {
  c->botoes = (uint16_t)(botoes & 0xfff);
  nucleo_brilho = 0;
  imagem_prepara(c);
  motor_c_quadro(c, botoes);
  return nucleo_brilho;
}

void nucleo_imagem(const Console* c, uint32_t* argb) { memcpy(argb, c->imagem, sizeof c->imagem); }

bool nucleo_carrega_estado(Console* c, const uint8_t* d, int n) { return console_abre(c, d, (size_t)n); }

uint8_t* nucleo_salva_estado(Console* c, int* n) { return motor_c_guarda(c, n); }

uint32_t crc32_de(const uint8_t* d, size_t n) {
  uint32_t c = ~0u;
  while (n--) {
    c ^= *d++;
    for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xedb88320u & (0u - (c & 1)));
  }
  return ~c;
}
