#ifndef MAGITEK_AUDIO_H
#define MAGITEK_AUDIO_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Independent SPC700/S-DSP hardware backend. No 65816 or IPL. Explicitly
 * initialize with caller-owned ARAM and a program counter; no game driver is
 * bundled. Output is signed interleaved stereo PCM at nominal 32000 Hz.
 * Contexts are independent; do not share one context across threads. */
#define MG_AUDIO_ARAM_BYTES 65536u
#define MG_AUDIO_RATE 32000u
#define MG_AUDIO_MAX_FRAMES 65536u
typedef struct MagitekAudio MagitekAudio;
MagitekAudio *magitek_audio_create(void);
void magitek_audio_free(MagitekAudio *a);
int magitek_audio_reset(MagitekAudio *a,const uint8_t *aram,size_t bytes,unsigned pc);
int magitek_audio_write_dsp(MagitekAudio *a,unsigned reg,unsigned value);
int magitek_audio_read_dsp(MagitekAudio *a,unsigned reg,uint8_t *out);
int magitek_audio_write_port(MagitekAudio *a,unsigned port,unsigned value);
int magitek_audio_read_port(MagitekAudio *a,unsigned port,uint8_t *out);
/* Capacity is in int16 samples, not bytes; produces exactly frames stereo
 * pairs. Success 1, invalid arguments 0 (no state or output mutation). */
int magitek_audio_render(MagitekAudio *a,int16_t *out,size_t frames,size_t capacity);
/* Isolated BRR instrument audition via real S-DSP. Resets audio context.
 * No FFVI song sequencing or SPC driver implied; pitch is raw DSP 14-bit
 * pitch, ADSR is a raw two-byte register pair (low byte ADSR1). */
int magitek_audio_audition_brr(MagitekAudio *a,const uint8_t *brr,size_t bytes,size_t loop,unsigned pitch,unsigned adsr);
int magitek_audio_audition_instrument(MagitekAudio *a,const uint8_t *data,size_t size,unsigned instrument,unsigned pitch,unsigned adsr);
#ifdef __cplusplus
}
#endif
#endif
