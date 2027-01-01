/* leitor de VP9 em caixa IVF (libvpx, BSD). Sem a biblioteca (SEM_VP9) nada abre, e o jogo fica com os filmes .mpg e as pecas CAM1 */
#ifndef VP9_H
#define VP9_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct Vp9 Vp9;
typedef struct { int l, a, passo[3]; const uint8_t* p[3]; bool cheio; } Vp9Quadro; /* cheio: cor sem reducao (4:4:4) */
Vp9* vp9_cria(int fios);
void vp9_solta(Vp9* v);
bool vp9_le(Vp9* v, const uint8_t* d, size_t n, Vp9Quadro* q); /* um pacote, um quadro; vale ate o proximo */
/* IVF: o pacote que comeca em *o, e *o passa ao seguinte. false: acabou ou esta quebrado */
bool ivf_pacote(const uint8_t* d, size_t n, size_t* o, const uint8_t** p, size_t* t);
#endif
