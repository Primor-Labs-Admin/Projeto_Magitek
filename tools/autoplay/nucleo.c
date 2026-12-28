/* O jogo em C do programa (jogo/motor_c.c) como biblioteca, para o jogador automatico e para repetir gravacoes.
 * Montar: make -C jogo build/jogador.so. Quem usa: apd.py e tools/bancada_replay.py. */
#include <stdlib.h>
#include <string.h>
#include "../../jogo/motor_c.h"
#include "../../jogo/nucleo.h"

static Console *c; static uint8_t *rom, *solto; static size_t rom_n; static uint32_t botoes; static bool sem_imagem, velho;

void *bench_alloc(uint32_t n){ return malloc(n); }
void bench_reset(void){                                                    /* desliga e liga; o save fica */
    velho = true; motor_c_desliga(c); console_liga(c); motor_c_liga(c, rom); botoes = 0;
}
int bench_load_rom(uint8_t *d, uint32_t n){
    if(c) nucleo_solta(c);
    free(rom); rom = d; rom_n = n & ~0x7fffu; if(n & 0x7fff) memmove(rom, rom + 512, rom_n);
    velho = true; c = nucleo_cria(rom, rom_n);
    return c && motor_c_liga(c, rom);
}
int bench_load_sram(uint8_t *d, uint32_t n){
    int ok = c && n == SAVE_BYTES;
    if(ok){ memcpy(c->save, d, n); bench_reset(); }
    free(d); return ok;
}
int bench_sram_size(void){ return SAVE_BYTES; }
uint8_t *bench_sram_dump(void){ return c->save; }
/* Estado do programa: um lugar parado, com os botoes desde ele quando o ponto foi feito no meio de algo. */
int bench_state_load(uint8_t *d, uint32_t n){ int ok; velho = true; ok = c && motor_c_abre(c, d, (int)n, NULL) == MOTOR_C_ABRIU; free(d); return ok; }
static int solto_n;                                                 /* velho: o jogo andou desde o ultimo estado tirado */
int bench_state_size(void){
    if(velho || !solto){ free(solto); solto = motor_c_guarda(c, &solto_n); velho = false; }
    return solto ? solto_n : 0;
}
uint8_t *bench_state_dump(void){ (void)bench_state_size(); return solto; }
void bench_set_buttons(uint32_t b){ botoes = b; }
void bench_run_frame(void){ velho = true; nucleo_sem_imagem = sem_imagem; nucleo_quadro(c, botoes); nucleo_sem_imagem = false; }
void bench_run_n(uint32_t b, int n){ botoes = b; while(n-- > 0) bench_run_frame(); }
void bench_skip(int v){ sem_imagem = v != 0; }
uint8_t *bench_wram(void){ return c->ram; }
uint8_t *bench_pixels(void){                                               /* RGBA, 256 x 224 */
    static uint8_t px[TELA_A * TELA_L * 4]; unsigned i; const uint32_t *p = &c->imagem[0][0];
    for(i = 0; i < TELA_A * TELA_L; i++){ px[4 * i] = (uint8_t)(p[i] >> 16); px[4 * i + 1] = (uint8_t)(p[i] >> 8); px[4 * i + 2] = (uint8_t)p[i]; px[4 * i + 3] = 255; }
    return px;
}
/* Que parte do jogo esta andando, pelo banco da interrupcao de video: C0 mapa, C1 luta, C3 menu, EE mapa-mundi. */
uint32_t bench_module(void){ return c->ram[0x1503]; }
