#include "vp9.h"
#include <stdlib.h>
#include <string.h>

bool ivf_pacote(const uint8_t* d, size_t n, size_t* o, const uint8_t** p, size_t* t) {
  if (n < 32 || memcmp(d, "DKIF", 4)) return false;
  if (!*o) *o = 32;
  if (*o > n || n - *o < 12) return false;
  size_t k = d[*o] | d[*o + 1] << 8 | d[*o + 2] << 16 | (size_t)d[*o + 3] << 24;
  if (!k || k > n - *o - 12) return false;
  *p = d + *o + 12; *t = k; *o += 12 + k;
  return true;
}

#ifdef SEM_VP9
Vp9* vp9_cria(int fios) { (void)fios; return NULL; }
void vp9_solta(Vp9* v) { (void)v; }
bool vp9_le(Vp9* v, const uint8_t* d, size_t n, Vp9Quadro* q) { (void)v; (void)d; (void)n; (void)q; return false; }
#else
#include <vpx/vp8dx.h>
#include <vpx/vpx_decoder.h>
struct Vp9 { vpx_codec_ctx_t c; };

Vp9* vp9_cria(int fios) {
  Vp9* v = calloc(1, sizeof *v);
  vpx_codec_dec_cfg_t g = { .threads = (unsigned)fios };
  if (!v || vpx_codec_dec_init(&v->c, vpx_codec_vp9_dx(), &g, 0)) { free(v); return NULL; }
  if (fios > 1) vpx_codec_control(&v->c, VP9D_SET_ROW_MT, 1);
  return v;
}
void vp9_solta(Vp9* v) { if (v) vpx_codec_destroy(&v->c); free(v); }
bool vp9_le(Vp9* v, const uint8_t* d, size_t n, Vp9Quadro* q) {
  vpx_codec_iter_t i = NULL;
  if (vpx_codec_decode(&v->c, d, (unsigned)n, NULL, 0)) return false;
  const vpx_image_t* m = vpx_codec_get_frame(&v->c, &i);
  if (!m || (m->fmt != VPX_IMG_FMT_I420 && m->fmt != VPX_IMG_FMT_I444)) return false;
  *q = (Vp9Quadro){ .l = (int)m->d_w, .a = (int)m->d_h, .cheio = m->fmt == VPX_IMG_FMT_I444 };
  for (int k = 0; k < 3; k++) { q->p[k] = m->planes[k]; q->passo[k] = m->stride[k]; }
  return true;
}
#endif
