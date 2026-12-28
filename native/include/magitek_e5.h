#ifndef MAGITEK_E5_H
#define MAGITEK_E5_H
/* A ultima tela do jogo (banco E5): "The End" sobre as estrelas, depois dos creditos. */
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void mg_e5_open(uint8_t *w, const uint8_t *rom);                           /* ate as duas legendas acesas */
void mg_e5_interrupt(uint8_t *w, const uint8_t *rom);                      /* o quadro de video */
void mg_e5_frame(uint8_t *w, const uint8_t *rom);                          /* espera um quadro e repoe as estrelas */
void mg_e5_the_end(uint8_t *w, const uint8_t *rom);                        /* a tela inteira: nao volta, como no original */
#ifdef __cplusplus
}
#endif
#endif
