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
/* o resto do arquivo, que tambem existe no motor */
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

/* So a ficha o, com a camera em (cx, cy) nas tres camadas. */
void campo_so_um(const uint8_t* ram, const uint8_t* rom, int o, int cx, int cy, uint16_t oam[256], uint8_t alto[32]) {
  static uint8_t w[0x20000];
  memcpy(w, ram, 0x2000);
  memcpy(w + 0x7800, ram + 0x7800, 0x300);
  for (int k = 0; k < 3; k++) { wr16(w + 0x5c + 8 * k, (unsigned)cx); wr16(w + 0x60 + 8 * k, (unsigned)cy); }
  wr16(w + 0x7f, 0);
  w[0xdd] = 2;
  wr16(w + 0x803, (unsigned)o);
  fora_sprites_draw(w, rom);
  for (int k = 0; k < 256; k++) oam[k] = (uint16_t)rd16(w + 0x300 + 2 * k);
  /* a rotina leva a ficha da frente das vagas 55 e 103 para 62 (ou 110) e 111, mas so a posicao: aqui vai junto o tamanho (peca de 32 pontos, como o Esper no gelo) */
  static const uint8_t leva[3][2] = { { 55, 62 }, { 55, 110 }, { 103, 111 } };
  if (!(w[0x868 + o] & 0x60)) for (int k = 0; k < 3; k++) {
    int de = leva[k][0], para = leva[k][1];
    unsigned t = w[0x500 + (de >> 2)] >> (de & 3) * 2 & 3;
    w[0x500 + (para >> 2)] = (uint8_t)((w[0x500 + (para >> 2)] & ~(3 << (para & 3) * 2)) | t << (para & 3) * 2);
  }
  memcpy(alto, w + 0x500, 32);
}
