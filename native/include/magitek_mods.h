#ifndef MAGITEK_MODS_H
#define MAGITEK_MODS_H
/* Os mods do programa que mudam regras (jogo/mods/). Na ROM eles trocam codigo do processador original, que o jogo em C
 * nao le; aqui estao as mesmas mudancas em C. Cada uma vale quando a troca do mod esta na ROM, entao as escolhas do jogador
 * continuam sendo so as da ROM. Outro mod que troque codigo precisa de uma versao em C aqui. */
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Trocas de codigo que o C conhece. 1 se o byte `at` da ROM faz parte de uma delas e ela esta inteira. */
int mg_mods_known(const uint8_t *rom, uint32_t at);

int mg_mod_run_always(const uint8_t *rom);                                 /* correr_sempre */
int mg_mod_dodge(const uint8_t *rom);                                      /* esquiva */
unsigned mg_mod_rewards(const uint8_t *rom);                               /* recompensas: dobra tantas vezes */

/* evolucao_espers: regras em docs/ESPERS.md, tabela em C3:F800 */
int mg_mod_espers(const uint8_t *rom);
void mg_mod_esper_sheet(uint8_t *w, const uint8_t *rom, unsigned sheet);   /* `sheet`: endereco da ficha na WRAM */
void mg_mod_esper_points(uint8_t *w, uint8_t esper, uint8_t points);
void mg_mod_esper_damage(uint8_t *w, const uint8_t *rom, uint8_t x);
int mg_mod_esper_choose(uint8_t *w, const uint8_t *rom, uint8_t esper, uint8_t row); /* 0: ainda nao pode */
#ifdef __cplusplus
}
#endif
#endif
