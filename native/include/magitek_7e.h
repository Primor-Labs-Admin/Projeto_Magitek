#ifndef MAGITEK_7E_H
#define MAGITEK_7E_H
/* O programa que a ROM guarda compactado em C2:686C e que roda em 7E:5000: as
 * quatro telas fora do campo, reescritas em C. Suas tabelas (cores, letras,
 * roteiros) sao abertas da ROM para a WRAM por mg_c1_extra_load. */
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* C2:6803, 6800, 6806 e 6809: abrem o programa e rodam a tela inteira: titulo,
 * creditos da abertura, a ilha que sobe e o mundo que se parte. */
void mg_c2_screen_title(uint8_t *w, const uint8_t *rom);
void mg_c2_screen_credits(uint8_t *w, const uint8_t *rom);
void mg_c2_screen_island(uint8_t *w, const uint8_t *rom);
void mg_c2_screen_ruin(uint8_t *w, const uint8_t *rom);
/* As mesmas telas com o programa ja aberto: 7E:5000, 5003, 5006 e 5009. */
void mg_7e_title(uint8_t *w, const uint8_t *rom);
void mg_7e_credits(uint8_t *w, const uint8_t *rom);
void mg_7e_island(uint8_t *w, const uint8_t *rom);
void mg_7e_ruin(uint8_t *w, const uint8_t *rom);
#ifdef __cplusplus
}
#endif
#endif
