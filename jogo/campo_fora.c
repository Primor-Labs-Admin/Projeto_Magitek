/* As pessoas do campo que estao fora da tela original. O jogo so desenha quem cai nas 256 colunas; aqui a mesma rotina,
 * na versao em C ja conferida com a original (native/src/magitek_c0e.c), roda numa copia da memoria com a camera
 * deslocada para cada lado. */
#include <string.h>
#include "largo.h"

/* a rotina usa pouca coisa da maquina; nomes proprios, para nao se misturar com native/ */
#define mg_hw_wram_seek fora_wram_seek
#define mg_hw_wram_put fora_wram_put
#define mg_hw_out fora_out
#define mg_hw_out16 fora_out16
#define mg_c0_peek fora_peek
#define mg_c0_sprites_draw fora_sprites_draw
/* o resto do arquivo, que com MOTOR_C=1 tambem existe no motor */
#define mg_c0_sprites_none fora_sprites_none
#define mg_c0_who_clear fora_who_clear
#define mg_c0_sprite_vram_clear fora_sprite_vram_clear
#define mg_c0_sprite_vram_common fora_sprite_vram_common
#define mg_c0_sprites_start fora_sprites_start
#define mg_c0_sprite_bits fora_sprite_bits
#define mg_c0_sprite_palettes fora_sprite_palettes
#define mg_c0_portrait fora_portrait
#define mg_c0_sprite_upload fora_sprite_upload
#define mg_c0_sprites_upload fora_sprites_upload
#define mg_c0_sprites_send fora_sprites_send
#define mg_c0_sprite_send_one fora_sprite_send_one
#define mg_c0_sprite_outline fora_sprite_outline
#define mg_c0_sprites_lead fora_sprites_lead
#define mg_c0_overlay_draw fora_overlay_draw
#define mg_c0_timer_draw fora_timer_draw
#define mg_c0_timer_font fora_timer_font
#if defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wparentheses"
#endif
#include "../native/src/magitek_c0e.c"

static uint32_t escreve_em;
void fora_wram_seek(uint32_t at) { escreve_em = at; }
void fora_wram_put(uint8_t* w, uint8_t v) { w[escreve_em++ & 0x1ffff] = v; }
void fora_out(uint16_t reg, uint8_t v) { (void)reg; (void)v; }
void fora_out16(uint16_t reg, unsigned v) { (void)reg; (void)v; }
uint8_t fora_peek(const uint8_t* w, const uint8_t* rom, uint32_t at) { (void)w; (void)rom; (void)at; return 0; }

/* Uma pessoa aparece de -16 a 247. Deslocando 264, as faixas se encaixam sem falha e sem repetir ninguem. */
#define PASSO 264

void campo_fora(const uint8_t* ram, const uint8_t* rom, Lista fora[2]) {
  static uint8_t w[0x20000];
  for (int i = 0; i < 2; i++) {
    int d = i ? PASSO : -PASSO;
    memcpy(w, ram, 0x2000);
    memcpy(w + 0x7800, ram + 0x7800, 0x300);
    for (int k = 0x5c; k <= 0x6c; k += 8) wr16(w + k, rd16(w + k) + (unsigned)d);
    fora_sprites_draw(w, rom);
    for (int k = 0; k < 256; k++) fora[i].oam[k] = (uint16_t)rd16(w + 0x300 + 2 * k);
    memcpy(fora[i].alto, w + 0x500, 32);
    fora[i].desvio = d;
  }
}
