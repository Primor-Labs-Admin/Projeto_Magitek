/* Roda o jogo inteiro em C, pelo mesmo motor do programa (jogo/motor_c.c). Com `original` no lugar de `c`, roda a ROM no
 * emulador LakeSnes, para comparar as duas telas.
 *
 *   jogo_em_c ROM c|original QUADROS PASTA [cada] [roteiro] [save]
 *
 * Compilar: make -C jogo build/jogo_em_c
 *
 * Grava em PASTA uma imagem a cada `cada` quadros (PPM) e, no fim, a WRAM e a memoria do som. roteiro: arquivo de linhas "quadro botoes"
 * (em hexadecimal, como $4218), que valem ate a linha seguinte, ou a palavra piloto, para o jogo andar sozinho.
 * save: os 8 KB da bateria (.srm). As imagens tem arte do jogo: nao vao para o repositorio. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "snes.h"
#include "../../jogo/motor_c.h"
#include "../../jogo/nucleo.h"

static Console *c; static Snes *s; static const uint8_t *ram;       /* so um dos dois anda */
static unsigned piloto, quadro, total, cada = 60, nrot; static const char *pasta;
static struct { unsigned quadro, botoes; } rot[4096];

/* Joga sozinho: na luta aperta A; fora dela anda, quase sempre para cima, e aperta A. */
static unsigned piloto_botoes(void){
    static const unsigned lados[8] = {0x800, 0x800, 0x100, 0x800, 0x200, 0x800, 0x400, 0x800};
    unsigned f = quadro % 36, a = f >= 24 && f < 32 ? 0x80 : 0;
    if(quadro < 600) return 0;
    if(ram[0x1503] != 0xc0 && ram[0x1503] != 0xee) return a;
    return f < 32 ? lados[quadro / 240 % 8] | a : 0;
}
static unsigned botoes(void){ unsigned i, v = 0; if(piloto) return piloto_botoes(); for(i = 0; i < nrot && rot[i].quadro <= quadro; i++) v = rot[i].botoes; return v; }
static void imagem(void){
    static uint8_t tela[512 * 480 * 4];
    char nome[512]; FILE *f; unsigned x, y;
    snprintf(nome, sizeof nome, "%s/%06u.ppm", pasta, quadro); f = fopen(nome, "wb");
    if(!f){ perror(nome); exit(1); }
    if(c) for(y = 0; y < 224; y++) for(x = 0; x < 256; x++){ uint32_t v = c->imagem[y][x]; memcpy(tela + ((y * 2 + 16) * 512 + x * 2) * 4, &v, 4); }
    else snes_setPixels(s, tela);
    fprintf(f, "P6 256 224 255\n");
    for(y = 0; y < 224; y++) for(x = 0; x < 256; x++){ const uint8_t *p = tela + ((y * 2 + 16) * 512 + x * 2) * 4; fputc(p[2], f); fputc(p[1], f); fputc(p[0], f); }
    fclose(f);
}
static void grava(const char *qual, const uint8_t *de, size_t n){
    char nome[512]; FILE *f;
    snprintf(nome, sizeof nome, "%s/%s", pasta, qual); f = fopen(nome, "wb");
    if(!f){ perror(nome); exit(1); }
    fwrite(de, 1, n, f); fclose(f);
}
int main(int n, char **a){
    FILE *f; uint8_t *dados = malloc(0x310000), save[SAVE_BYTES]; size_t t; bool original;
    if(n < 5) return 2;
    f = fopen(a[1], "rb"); if(!f){ perror(a[1]); return 1; }
    t = fread(dados, 1, 0x310000, f); fclose(f);
    dados += t & 0x7fff; t -= t & 0x7fff;
    original = !strcmp(a[2], "original"); total = (unsigned)atoi(a[3]); pasta = a[4];
    if(n > 5) cada = (unsigned)atoi(a[5]);
    if(n > 6 && !strcmp(a[6], "piloto")) piloto = 1;
    else if(n > 6){ f = fopen(a[6], "r"); if(!f){ perror(a[6]); return 1; } while(nrot < 4096 && fscanf(f, "%u %x", &rot[nrot].quadro, &rot[nrot].botoes) == 2) nrot++; fclose(f); }
    if(original){ s = snes_init(); if(!snes_loadRom(s, dados, (int)t)) return 1; ram = s->ram; }
    else { c = nucleo_cria(dados, t); if(!c || !motor_c_liga(c, dados)) return 1; ram = c->ram; }
    if(n > 7){ f = fopen(a[7], "rb"); if(!f || fread(save, 1, sizeof save, f) != sizeof save){ perror(a[7]); return 1; } fclose(f); memcpy(c ? c->save : s->cart->ram, save, sizeof save); }
    while(quadro < total){
        unsigned v = botoes(), i, b = 0;
        for(i = 0; i < 12; i++) b |= (v >> (15 - i) & 1) << i;             /* $4218: bit 15 = B ... bit 4 = R */
        if(c) nucleo_quadro(c, b);
        else { for(i = 0; i < 12; i++) snes_setButtonState(s, 1, (int)i, b >> i & 1); snes_runFrame(s); }
        if(++quadro % cada == 0) imagem();
    }
    imagem(); grava("wram.bin", ram, 0x20000); grava("som.bin", c ? c->som.ram : s->apu->ram, 0x10000);
    return 0;
}
