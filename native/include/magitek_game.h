#ifndef MAGITEK_GAME_H
#define MAGITEK_GAME_H
/* O jogo inteiro ligado: campo, batalha, mapa-mundi, menus, cenas e finais.
 * Quem chama instala antes, em magitek_hw.h, os ganchos de video, quadro, linha
 * e som, e a memoria do save. Usa os ganchos de magitek_c0.h e magitek_c2.h. */
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void mg_game_link(const uint8_t *rom);                                     /* liga os modulos; `rom` tem de continuar viva */
void mg_game_battle(uint8_t *w, const uint8_t *rom);                       /* C2:0000: uma luta inteira */
void mg_game(uint8_t *w, const uint8_t *rom);                              /* desde ligar o console; nao volta */
/* Continua um jogo parado em `place` (mg_hw_resting), logo depois de mostrar um quadro; tambem nao volta. A WRAM, o video,
 * a posicao de $2181 (mg_hw_wram_seek) e o ultimo $4200 (mg_hw_set_interrupts) tem de ser os daquele instante. */
void mg_game_resume(uint8_t *w, const uint8_t *rom, unsigned place);
#ifdef __cplusplus
}
#endif
#endif
