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
#ifdef __cplusplus
}
#endif
#endif
