/* Leitor de PNG para a arte do menu: 8 bits por canal, RGB ou RGBA, sem entrelacar. */
#ifndef JOGO_PNG_H
#define JOGO_PNG_H
#include <stddef.h>
#include <stdint.h>

/* devolve os pixels em 0xAARRGGBB (liberar com free) ou NULL */
uint32_t* png_le(const uint8_t* d, size_t n, int* largura, int* altura);
#endif
