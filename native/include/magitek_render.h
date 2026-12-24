#ifndef MAGITEK_RENDER_H
#define MAGITEK_RENDER_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Raw SNES planar tiles. 2/3/4 bpp; 8x8 indexed pixels. flags: H=1 V=2.
 * Exact length required; outputs staged and untouched on error. */
int magitek_decode_tile(const uint8_t *tile,size_t len,unsigned bpp,unsigned flags,uint8_t *out,size_t cap);
/* One monster sprite as stored, before battle placement, imp substitution,
 * status effects, overlap cropping or palette-slot assignment. Always 128x128
 * RGBA, top-left anchored, unused/transparent pixels zero. flip applies to the
 * complete 64/128 square. data is a verified ROM (caller) or validated MGAS. */
#define MG_MONSTER_RGBA_BYTES (128u*128u*4u)
int magitek_render_monster(const uint8_t *data,size_t size,unsigned monster,unsigned flip,uint8_t *out,size_t cap);
/* Sprite attack graphics record + frame ordinal, not script index/effect ID.
 * Renders 16x16 metasprites into a transparent 256x224 plane at anchor x/y.
 * Caller selects palette, graphics record and flip using battle context.
 * Supports standard sprite graphics (not BG/Mode7, common-frame overrides,
 * palette animation, PPU color math or tile-slot sharing). No state mutation. */
#define MG_EFFECT_RGBA_BYTES (256u*224u*4u)
int magitek_render_effect(const uint8_t *data,size_t size,unsigned graphics,unsigned frame,unsigned palette,
                         int x,int y,unsigned flip,uint8_t *out,size_t cap);
/* BRR instrument descriptor. Loop is a byte offset in the BRR payload,
 * not PCM samples; equal to bytes means no loop. Pitch/ADSR raw words (no interpretation here). */
typedef struct { uint32_t bytes,loop; uint16_t pitch,adsr; } MagitekInstrument;
int magitek_instrument_info(const uint8_t *data,size_t size,unsigned id,MagitekInstrument *out);
/* Decode complete instrument via the shared TRS/LakeSnes BRR primitive.
 * Returns sample count via written, does not replay loop or apply ADSR. */
int magitek_instrument_pcm(const uint8_t *data,size_t size,unsigned id,int16_t *out,size_t cap,size_t *written);
#ifdef __cplusplus
}
#endif
#endif
