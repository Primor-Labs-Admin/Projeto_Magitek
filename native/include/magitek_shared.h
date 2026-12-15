#ifndef MAGITEK_SHARED_H
#define MAGITEK_SHARED_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* RGB24, exact alias or disjoint buffers only. 0 success, -1 invalid. */
int magitek_display_mask(uint8_t *dst,size_t dst_len,const uint8_t *src,size_t src_len,size_t w,size_t h,int mode);
/* Independent presentation utility, not map geometry. */
int magitek_nearest_row(const uint8_t *kind,size_t count,int *nearest,size_t capacity);
/* Host pacing only: no game ticks or audio changes. */
int magitek_fast_forward(int *active,int request,int eligible);
double magitek_frame_ms(int active);
int magitek_sha256(const uint8_t *data,size_t len,uint8_t out[32]);
/* FF3 USA 1.0 only; success 1, wrong digest 0, invalid input -1. */
int magitek_rom_verify(const uint8_t *data,size_t len,size_t *offset);
#ifdef __cplusplus
}
#endif
#endif
