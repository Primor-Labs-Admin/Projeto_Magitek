#ifndef MAGITEK_HW_H
#define MAGITEK_HW_H
/* Porta de saida das rotinas descompiladas que falam com o console: video,
 * DMA, som e a memoria do cartucho (save). O codigo em C chama mg_hw_out na
 * mesma ordem em que o original grava os registradores; quem usa a biblioteca
 * instala o gancho que os atende. Sem gancho as escritas sao ignoradas. */
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Pedido ao modulo de som (C5:0004): os parametros estao em $1300-$1302 da WRAM. */
#define MG_HW_SOUND 0xc504u
/* Ligar o modulo de som (C5:0000), uma vez, ao ligar o console. */
#define MG_HW_SOUND_START 0xc500u
#define MG_HW_SRAM_SIZE 0x2000u                                            /* 8 KiB em 30:6000 */
typedef void (*MgHwOut)(void *user, uint16_t reg, uint8_t value);
void mg_hw_set_hook(MgHwOut out, void *user);
void mg_hw_set_sram(uint8_t *sram);                                        /* NULL: sem save */
uint8_t *mg_hw_sram(void);                                                 /* nunca NULL */
void mg_hw_out(uint16_t reg, uint8_t value);
void mg_hw_out16(uint16_t reg, unsigned value);                            /* reg e reg + 1 */
void mg_hw_out_twice(uint16_t reg, unsigned value);                        /* registrador de escrita dupla */
/* Porta sequencial da WRAM ($2180-$2183): algumas rotinas continuam de onde a anterior parou. */
void mg_hw_wram_seek(uint32_t at);
uint32_t mg_hw_wram_tell(void);
void mg_hw_wram_put(uint8_t *w, uint8_t value);
/* Controles: o valor de $4218 e de $421A (botoes apertados agora). */
void mg_hw_set_pads(uint16_t first, uint16_t second);
uint16_t mg_hw_pad(unsigned which);
/* Portas de resposta do som ($2140 a $2143): o que o programa de som devolve. */
void mg_hw_set_sound_ports(const uint8_t *four);
uint8_t mg_hw_sound_port(unsigned which);
/* Quem tem um processador de som ligado responde na hora, a cada leitura; NULL volta aos valores fixos. */
typedef uint8_t (*MgHwPort)(void *user, unsigned which);
void mg_hw_set_sound_reader(MgHwPort read, void *user);
int mg_hw_sound_live(void);                                                /* ha quem responda */
/* Espera pelo proximo quadro: quem roda o jogo mostra a tela aqui. */
typedef void (*MgHwWait)(void *user);
/* Onde o jogo esta parado quando chama o gancho do quadro. Nos tres lugares marcados nada mais esta em andamento: tudo o
 * que ele sabe esta na WRAM e no video, e mg_game_resume continua dali. MG_HW_REST_NONE no resto do tempo. */
enum { MG_HW_REST_NONE, MG_HW_REST_FIELD, MG_HW_REST_FOOT, MG_HW_REST_SHIP };
void mg_hw_rest(unsigned place);
unsigned mg_hw_resting(void);
void mg_hw_set_wait(MgHwWait wait, void *user);
void mg_hw_wait(void);
/* O quadro a mais das cenas em que a conta de um quadro nao cabia no console. O conferidor, que so olha as contas, o dispensa. */
void mg_hw_set_wait_late(MgHwWait wait, void *user);
void mg_hw_wait_late(void);
/* Espera a linha marcada em $4209-$420A, no meio do desenho do quadro: quem mostra a tela linha a linha para aqui. */
void mg_hw_set_wait_line(MgHwWait wait, void *user);
void mg_hw_wait_line(void);
/* Espera a imagem ja ter comecado (umas 30 linhas). O menu desliga o HDMA nesse ponto, e o ultimo valor mandado
 * por ele ($212C, as camadas ligadas) continua valendo na tela seguinte. */
void mg_hw_set_wait_picture(MgHwWait wait, void *user);
void mg_hw_wait_picture(void);
/* O ultimo valor gravado em $4200: quais interrupcoes estao ligadas. */
uint8_t mg_hw_interrupts(void);
void mg_hw_set_interrupts(uint8_t value);
/* Tudo o que este arquivo guarda. Quem roda mais de um jogo no mesmo programa guarda e repoe ao trocar de um para outro. */
typedef struct {
    MgHwOut out; void *user; uint8_t *sram; uint32_t at;
    MgHwWait frame_wait, late_wait, line_wait, picture_wait; void *frame_user, *late_user, *line_user, *picture_user;
    MgHwPort reader_read; void *reader_user;
    uint16_t pad[2]; uint8_t sound_ports[4], interrupts, resting;
} MgHwState;
void mg_hw_keep(MgHwState *state);
void mg_hw_put(const MgHwState *state);
#ifdef __cplusplus
}
#endif
#endif
