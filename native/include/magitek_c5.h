#ifndef MAGITEK_C5_H
#define MAGITEK_C5_H
/* O lado do console do programa de som (banco C5) do FF3 USA 1.0, reescrito em
 * C a partir do codigo de maquina da ROM: envia o programa, as musicas e os
 * instrumentos ao processador de som pelas portas $2140 a $2143. Os dados saem
 * de `rom`. Quem atende as portas instala mg_hw_set_sound_reader
 * (magitek_hw.h); sem ele, todo envio conta como recebido. */
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void mg_c5_start(uint8_t *w, const uint8_t *rom);                          /* C5:0000, ao ligar o console */
void mg_c5_command(uint8_t *w, const uint8_t *rom);                        /* C5:0004, o pedido de $1300 a $1303 */
#ifdef __cplusplus
}
#endif
#endif
