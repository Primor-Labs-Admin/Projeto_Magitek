/* Roda o jogo inteiro em C (mg_game) sobre o video e o som do LakeSnes, sem os processadores: o 65816 e o SPC700 ficam parados e
 * so o codigo de native/ decide o que acontece. Com `original` no lugar de `c`, roda a ROM no nucleo completo, para
 * comparar as duas telas.
 *
 *   jogo_em_c ROM c|original QUADROS PASTA [cada] [roteiro] [save]
 *
 * Compilar: make -C native; depois cc -O2 -Ioracle/lakesnes -Inative/include -Ijogo tools/descomp/jogo_em_c.c jogo/som_c.c oracle/lakesnes/*.c
 * native/src/magitek_{c0,c1,c2,c3,ee}*.c native/src/magitek_{c5,e5,7e,d4,game,hw,spc}.c -lm -o jogo_em_c (com bash)
 *
 * Grava em PASTA uma imagem a cada `cada` quadros (PPM) e, no fim, a WRAM e a memoria do som. roteiro: arquivo de linhas "quadro botoes"
 * (em hexadecimal, como $4218), que valem ate a linha seguinte, ou a palavra piloto, para o jogo andar sozinho.
 * save: os 8 KB da bateria (.srm). As imagens tem arte do jogo: nao vao para o repositorio. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "snes.h"
#include "magitek_c5.h"
#include "magitek_game.h"
#include "magitek_hw.h"
#include "som_c.h"

static Snes *s; static const uint8_t *rom; static jmp_buf fim;
static unsigned piloto, quadro, total, cada = 60, nrot; static const char *pasta;
static struct { unsigned quadro, botoes; } rot[4096];
static uint8_t sram[0x2000], tela[512 * 480 * 4]; static int16_t som[2 * 534];

/* Joga sozinho: na luta aperta A; fora dela anda, quase sempre para cima, e aperta A. */
static unsigned piloto_botoes(void){
    static const unsigned lados[8] = {0x800, 0x800, 0x100, 0x800, 0x200, 0x800, 0x400, 0x800};
    unsigned f = quadro % 36, a = f >= 24 && f < 32 ? 0x80 : 0;
    if(quadro < 600) return 0;
    if(s->ram[0x1503] != 0xc0 && s->ram[0x1503] != 0xee) return a;
    return f < 32 ? lados[quadro / 240 % 8] | a : 0;
}
static unsigned botoes(void){ unsigned i, v = 0; if(piloto) return piloto_botoes(); for(i = 0; i < nrot && rot[i].quadro <= quadro; i++) v = rot[i].botoes; return v; }
static void imagem(void){
    char nome[512]; FILE *f; unsigned x, y;
    snprintf(nome, sizeof nome, "%s/%06u.ppm", pasta, quadro); f = fopen(nome, "wb");
    if(!f){ perror(nome); exit(1); }
    snes_setPixels(s, tela); fprintf(f, "P6 256 224 255\n");
    for(y = 0; y < 224; y++) for(x = 0; x < 256; x++){ const uint8_t *p = tela + ((y * 2 + 16) * 512 + x * 2) * 4; fputc(p[2], f); fputc(p[1], f); fputc(p[0], f); }
    fclose(f);
}
static void grava(const char *qual, const uint8_t *de, size_t n){
    char nome[512]; FILE *f;
    snprintf(nome, sizeof nome, "%s/%s", pasta, qual); f = fopen(nome, "wb");
    if(!f){ perror(nome); exit(1); }
    fwrite(de, 1, n, f); fclose(f);
}
static void fim_do_quadro(void){
    quadro++; snes_setSamples(s, som, 534);
    if(quadro % cada == 0) imagem();
}
static void passa(void){ bool antes = s->inVblank; snes_cpuIdle(s, false); if(s->inVblank && !antes){ fim_do_quadro(); if(quadro >= total) longjmp(fim, 1); } }
static void ate_apagar(void *u){
    (void)u;
    while(s->inVblank) passa();
    while(!s->inVblank) passa();
    mg_hw_set_pads((uint16_t)botoes(), 0);
}
static void ate_linha(void *u){ (void)u; if(!(mg_hw_interrupts() & 0x30) || (!s->inVblank && s->vPos > s->vTimer)) return; while(s->vPos == s->vTimer) passa(); while(s->vPos != s->vTimer) passa(); }
static void ate_imagem(void *u){ (void)u; while(s->inVblank || s->vPos < 30) passa(); }
/* Uma volta do laco de espera do original leva uns 70 ciclos. */
static uint8_t porta(void *u, unsigned qual){ unsigned i; (void)u; for(i = 0; i < 12; i++) passa(); return snes_read(s, 0x2140 + qual); }
static void escreve(void *u, uint16_t reg, uint8_t v){
    (void)u;
    if(reg == MG_HW_SOUND_START){ mg_c5_start(s->ram, rom); return; }
    if(reg == MG_HW_SOUND){ mg_c5_command(s->ram, rom); return; }
    if(reg < 0x2100 || reg >= 0x4380) return;                              /* a marca de uma chamada de modulo */
    snes_write(s, reg, v);
    if(reg == 0x420b) while(s->dma->dmaState) passa();
}
int main(int n, char **a){
    FILE *f; uint8_t *dados = malloc(0x310000); size_t t; bool original;
    if(n < 5) return 2;
    f = fopen(a[1], "rb"); if(!f){ perror(a[1]); return 1; }
    t = fread(dados, 1, 0x310000, f); fclose(f);
    original = !strcmp(a[2], "original"); total = (unsigned)atoi(a[3]); pasta = a[4];
    if(n > 5) cada = (unsigned)atoi(a[5]);
    if(n > 6 && !strcmp(a[6], "piloto")) piloto = 1;
    else if(n > 6){ f = fopen(a[6], "r"); if(!f){ perror(a[6]); return 1; } while(nrot < 4096 && fscanf(f, "%u %x", &rot[nrot].quadro, &rot[nrot].botoes) == 2) nrot++; fclose(f); }
    rom = dados + (t & 0x7fff); s = snes_init(); s->ramFill = 0;
    if(!snes_loadRom(s, dados, (int)t)) return 1;
    snes_reset(s, true);
    if(n > 7){ f = fopen(a[7], "rb"); if(!f || fread(sram, 1, sizeof sram, f) != sizeof sram){ perror(a[7]); return 1; } fclose(f); memcpy(s->cart->ram, sram, sizeof sram); }
    if(original){
        static const uint8_t ordem[12] = {4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}; unsigned i;     /* $4218: bit 15 = B ... bit 4 = R */
        for(; quadro < total;){ for(i = 0; i < 12; i++) snes_setButtonState(s, 1, 15 - ordem[i], botoes() >> ordem[i] & 1); snes_runFrame(s); fim_do_quadro(); }
    } else {
        mg_hw_set_hook(escreve, NULL); mg_hw_set_wait(ate_apagar, NULL); mg_hw_set_wait_line(ate_linha, NULL); mg_hw_set_wait_picture(ate_imagem, NULL); mg_hw_set_sound_reader(porta, NULL); mg_hw_set_sram(sram);
        som_c_liga(s, true);
        if(!setjmp(fim)) mg_game(s->ram, rom);
    }
    imagem(); grava("wram.bin", s->ram, sizeof s->ram); grava("som.bin", s->apu->ram, 0x10000);
    return 0;
}
