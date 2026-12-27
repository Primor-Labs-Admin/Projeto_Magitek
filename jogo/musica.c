#include "musica.h"
#include <SDL.h>
#include "tela.h"

EMBUTE(arte_musica, "arte/musica.wav")

/* em amostras do arquivo; os mesmos numeros de tools/prepara_musica.py */
#define VOLTA 584160
#define FIM 2587616
#define SUBIDA 1.5f /* segundos ate o volume cheio */

static int16_t* som;   /* a musica inteira, ja na taxa da saida */
static int volta, fim, pos, tocou;
static bool tentou;

static void abre(int taxa) {
  SDL_AudioSpec s;
  SDL_AudioCVT c;
  Uint8* d;
  Uint32 n;
  tentou = true;
  if (!SDL_LoadWAV_RW(SDL_RWFromConstMem(arte_musica, (int)(arte_musica_fim - arte_musica)), 1, &s, &d, &n)) return;
  if (s.format == AUDIO_S16SYS && s.channels == 2 && n >= FIM * 4u && SDL_BuildAudioCVT(&c, s.format, 2, s.freq, AUDIO_S16SYS, 2, taxa) >= 0) {
    c.len = FIM * 4;
    if ((c.buf = SDL_malloc((size_t)c.len * (size_t)c.len_mult))) {
      SDL_memcpy(c.buf, d, (size_t)c.len);
      if (SDL_ConvertAudio(&c)) SDL_free(c.buf);
      else {
        som = (int16_t*)c.buf;
        fim = c.len_cvt / 4;
        volta = (int)((Sint64)VOLTA * taxa / s.freq);
      }
    }
  }
  SDL_FreeWAV(d);
}

void musica_recomeca(void) { pos = tocou = 0; }

bool musica_som(int16_t* a, int n, int taxa) {
  if (!tentou) abre(taxa);
  if (!som || fim <= volta) return false;
  for (int i = 0; i < n; i++, tocou += tocou < taxa * 10) {
    float v = tocou / (taxa * SUBIDA);
    if (v > 1) v = 1;
    a[2 * i] = (int16_t)(som[2 * pos] * v);
    a[2 * i + 1] = (int16_t)(som[2 * pos + 1] * v);
    if (++pos >= fim) pos = volta;
  }
  return true;
}
