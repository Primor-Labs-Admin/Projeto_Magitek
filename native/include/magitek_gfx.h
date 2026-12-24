#ifndef MAGITEK_GFX_H
#define MAGITEK_GFX_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* SNES graphics decoding straight from caller-owned ROM bytes (headerless FF3 USA 1.0, HiROM).
 * Nothing here stores or embeds game data: all functions read what the caller passes.
 * Return 1 on success, 0 on bad arguments or out-of-range reads. */
int magitek_gfx_hirom_to_file(uint32_t snes_addr, uint32_t *file_off);          /* $C0:0000-$FF:FFFF */
int magitek_gfx_tile4(const uint8_t *rom, size_t size, uint32_t off, uint8_t out[64]); /* 4bpp planar, 32 bytes */
int magitek_gfx_tile2(const uint8_t *rom, size_t size, uint32_t off, uint8_t out[64]); /* 2bpp planar, 16 bytes */
uint32_t magitek_gfx_bgr555_to_rgba(uint16_t c);                                  /* 0xAABBGGRR little-endian bytes R,G,B,A */
/* Draw n consecutive 4bpp tiles from rom[off] into an RGBA sheet (cols tiles per row).
 * pal: 16 BGR555 colors; index 0 is drawn transparent (alpha 0). rgba must hold cols*8 * rows*8 * 4 bytes. */
int magitek_gfx_sheet4(const uint8_t *rom, size_t size, uint32_t off, unsigned n, unsigned cols,
                       const uint16_t pal[16], uint8_t *rgba, size_t cap);
#ifdef __cplusplus
}
#endif
#endif
