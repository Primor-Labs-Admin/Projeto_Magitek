#ifndef MAGITEK_SHARED_H
#define MAGITEK_SHARED_H
#include <stddef.h>
#include <stdint.h>
#include "shared/ct_hd_present.h"
#ifdef __cplusplus
extern "C" {
#endif
#include "shared/external_pcm.h"
/* RGB24, exact alias or disjoint buffers only. 0 success, -1 invalid. */
int magitek_display_mask(uint8_t *dst,size_t dst_len,const uint8_t *src,size_t src_len,size_t w,size_t h,int mode);
/* Independent presentation utility, not map geometry. */
int magitek_nearest_row(const uint8_t *kind,size_t count,int *nearest,size_t capacity);
/* Host pacing only: no game ticks or audio changes. */
int magitek_fast_forward(int *active,int request,int eligible);
double magitek_frame_ms(int active);
/* Presentation only. Caller establishes replacement authority and resolved
 * lower plane. Invalid sizes/aliasing fail without output; missing atlas falls
 * back to original nearest-neighbor. 1 complete, 0 refused. */
int magitek_hd_present_rgb24(const uint8_t *base,size_t base_bytes,unsigned w,unsigned h,unsigned factor,
    const CtHdCell *map,size_t map_count,const CtHdAtlas *atlas,
    const uint8_t *under,size_t under_bytes,const uint8_t *under_ok,size_t under_count,
    uint8_t *out,size_t out_bytes);
/* CtExternalPcmWav/CtExternalPcmFree (shared/external_pcm.h) provide local
 * external WAV PCM16 -> stereo 32040 Hz; no SPC sequence playback. */
/* BRR block, 9 bytes -> 16 PCM16 samples. History contains preceding two
 * decoded PCM16 samples (even, oldest then newest). 1 success, 0 refused.
 * Input/output may alias because all writes are staged; history and output
 * must be disjoint. No loop scheduling, interpolation, ADSR or SPC. */
int magitek_brr_decode_block(const uint8_t *block,size_t bytes,int16_t history[2],int16_t *out,size_t samples);
int magitek_sha256(const uint8_t *data,size_t len,uint8_t out[32]);
/* FF3 USA 1.0 only; success 1, wrong digest 0, invalid input -1. */
int magitek_rom_verify(const uint8_t *data,size_t len,size_t *offset);
#ifdef __cplusplus
}
#endif
#endif
