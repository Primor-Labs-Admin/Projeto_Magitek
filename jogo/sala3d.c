#include "sala3d.h"
#include <SDL.h>
#include <SDL_opengl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "arquivos.h"
#include "largo.h"
#include "luta3d.h"
#include "nucleo.h"
#include "png.h"
#include "tela.h"

#define FUNCOES(F) \
  F(PFNGLCREATESHADERPROC, glCreateShader) F(PFNGLSHADERSOURCEPROC, glShaderSource) F(PFNGLCOMPILESHADERPROC, glCompileShader) \
  F(PFNGLCREATEPROGRAMPROC, glCreateProgram) F(PFNGLATTACHSHADERPROC, glAttachShader) F(PFNGLLINKPROGRAMPROC, glLinkProgram) \
  F(PFNGLDELETESHADERPROC, glDeleteShader) F(PFNGLGETPROGRAMIVPROC, glGetProgramiv) F(PFNGLUSEPROGRAMPROC, glUseProgram) \
  F(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) F(PFNGLUNIFORM4FPROC, glUniform4f) F(PFNGLUNIFORM1FPROC, glUniform1f) \
  F(void (APIENTRY*)(GLenum, GLenum), glBlendFunc) F(void (APIENTRY*)(GLfloat, GLfloat, GLfloat, GLfloat), glColor4f) \
  F(PFNGLGENBUFFERSPROC, glGenBuffers) F(PFNGLBINDBUFFERPROC, glBindBuffer) F(PFNGLBUFFERDATAPROC, glBufferData) F(PFNGLDELETEBUFFERSPROC, glDeleteBuffers) \
  F(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers) F(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer) F(PFNGLDELETEFRAMEBUFFERSPROC, glDeleteFramebuffers) \
  F(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D) F(PFNGLFRAMEBUFFERRENDERBUFFERPROC, glFramebufferRenderbuffer) F(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus) \
  F(PFNGLGENRENDERBUFFERSPROC, glGenRenderbuffers) F(PFNGLBINDRENDERBUFFERPROC, glBindRenderbuffer) F(PFNGLDELETERENDERBUFFERSPROC, glDeleteRenderbuffers) \
  F(PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC, glRenderbufferStorageMultisample) F(PFNGLBLITFRAMEBUFFERPROC, glBlitFramebuffer) \
  F(PFNGLGENERATEMIPMAPPROC, glGenerateMipmap) F(PFNGLACTIVETEXTUREPROC, glActiveTexture) \
  F(void (APIENTRY*)(GLbitfield), glPushAttrib) F(void (APIENTRY*)(void), glPopAttrib) F(void (APIENTRY*)(GLbitfield), glPushClientAttrib) \
  F(void (APIENTRY*)(void), glPopClientAttrib) F(void (APIENTRY*)(GLenum), glDisable) F(void (APIENTRY*)(GLenum), glEnable) \
  F(void (APIENTRY*)(GLenum), glDepthFunc) F(void (APIENTRY*)(GLboolean), glDepthMask) F(void (APIENTRY*)(GLint, GLint, GLsizei, GLsizei), glViewport) \
  F(void (APIENTRY*)(GLboolean, GLboolean, GLboolean, GLboolean), glColorMask) \
  F(void (APIENTRY*)(GLfloat, GLfloat, GLfloat, GLfloat), glClearColor) F(void (APIENTRY*)(GLbitfield), glClear) \
  F(void (APIENTRY*)(GLsizei, GLuint*), glGenTextures) F(void (APIENTRY*)(GLsizei, const GLuint*), glDeleteTextures) F(void (APIENTRY*)(GLenum, GLuint), glBindTexture) \
  F(void (APIENTRY*)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*), glTexImage2D) F(void (APIENTRY*)(GLenum, GLenum, GLint), glTexParameteri) \
  F(void (APIENTRY*)(GLenum), glEnableClientState) F(void (APIENTRY*)(GLenum), glDisableClientState) F(void (APIENTRY*)(GLint, GLenum, GLsizei, const void*), glVertexPointer) \
  F(void (APIENTRY*)(GLint, GLenum, GLsizei, const void*), glTexCoordPointer) F(void (APIENTRY*)(GLenum, GLsizei, GLenum, const void*), glDrawElements) \
  F(void (APIENTRY*)(GLenum), glBegin) F(void (APIENTRY*)(void), glEnd) F(void (APIENTRY*)(GLfloat, GLfloat, GLfloat), glVertex3f) \
  F(void (APIENTRY*)(GLfloat, GLfloat), glTexCoord2f) F(void (APIENTRY*)(GLenum, GLint*), glGetIntegerv) F(void (APIENTRY*)(GLenum, GLint), glPixelStorei)
#define DECLARA(tipo, nome) static __typeof__((tipo)0) p_##nome;
FUNCOES(DECLARA)

#define CELA 112                            /* cada pessoa e desenhada sozinha num quadrado destes */
#define MEIO_X 56
#define PE 63                               /* a linha do pe dentro dele */
#define PESSOAS 24
#define CARTELA (CELA * 5)

typedef struct { int mapa; char nome[80]; } Sala;
static char pasta[1000];
static Sala salas[64];
static int n_salas;

static struct { int qual, l, a, x0, y0, indices; GLuint vertices, faces, textura; } posta = { .qual = -1 };
/* o que se mexe na sala (arquivo .ani), so onde o original ja mexia: rodas, fumaca, vapor e a chama dos lampioes */
#define ANIMA 48
typedef struct { char tipo; int de, quantos; float x, d, h, lado; } Anima;
static Anima anima[ANIMA];
static int n_anima, fixos;                  /* fixos: indices antes da primeira roda */
static GLuint t_efeitos, t_sombra;
static uint8_t* alturas;                    /* o piso em meios pontos, uma casa a cada 4 pontos; NULL: tudo no chao */
static int alt_l, alt_a;
static GLuint programa, t_pessoas, fb, fb_liso, r_cor, r_fundo, t_liso;
static GLint u_camera, u_luz, u_modo, u_giro;
static int fb_l, fb_a, pronto;              /* pronto: 1 sim, -1 esta placa nao serve */

static void acha_sala(const char* nome) {
  int m;
  size_t n = strlen(nome);
  if (n_salas == 64 || n < 9 || n > 70 || strcmp(nome + n - 4, ".m3d") || sscanf(nome, "mapa-%d-", &m) != 1) return;
  for (int i = 0; i < n_salas; i++) if (salas[i].mapa == m) return;
  salas[n_salas].mapa = m;
  memcpy(salas[n_salas].nome, nome, n - 4);
  salas[n_salas++].nome[n - 4] = 0;
}
void sala3d_prepara(const char* p) {
  snprintf(pasta, sizeof pasta, "%s", p);
  n_salas = 0;
  arq_lista(p, acha_sala);
}

static int par(const uint8_t* p) { return p[0] | p[1] << 8; }
static int qual_sala(int mapa) {
  if (mapa == 20) mapa = 19; /* a mesma cidade, no prologo e depois */
  for (int i = 0; i < n_salas; i++) if (salas[i].mapa == mapa) return i;
  return -1;
}

/* gl_Vertex: x, d (linha do chao) e h (altura), em pontos do mapa. Vista reta, na posicao do original: tela = (x, d - h), sem perspectiva; d + h so diz quem fica na frente. camera: x, d, metade da largura e da altura da vista */
static const char vert[] = "uniform vec4 camera, giro; uniform float modo; varying vec2 onde; varying vec4 tinta;\n"
  "void main() {\n"
  "  onde = gl_MultiTexCoord0.xy; tinta = gl_Color;\n"
  "  if (modo > 1.5 && modo < 2.5) { gl_Position = vec4(gl_Vertex.xy, 0.0, 1.0); return; }\n"
  "  vec2 g = vec2(gl_Vertex.x - giro.x, gl_Vertex.z - giro.y);\n"
  "  float x = giro.x + g.x * giro.w + g.y * giro.z - camera.x, d = gl_Vertex.y - camera.y, h = giro.y + g.y * giro.w - g.x * giro.z;\n"
  "  gl_Position = vec4(x / camera.z, (h - d) / camera.w, -(d + h) / 3000.0, 1.0);\n"
  "}";
static const char frag[] = "uniform sampler2D t; uniform float luz, modo; varying vec2 onde; varying vec4 tinta;\n"
  "void main() { vec4 c = texture2D(t, onde); if (modo < 1.5 && c.a < 0.5 || modo > 3.5 && c.a < 0.08) discard; gl_FragColor = modo > 2.5 ? vec4(c.rgb * tinta.rgb * luz, c.a * tinta.a) : vec4(c.rgb * luz * (modo > 0.5 && modo < 1.5 ? tinta.r : 1.0), 1.0); }";

static bool inicia(void) {
  if (pronto) return pronto > 0;
  pronto = -1;
  SDL_RendererInfo i;
  if (SDL_GetRendererInfo(tela_quem_desenha(), &i) || strcmp(i.name, "opengl")) return false;
#define PEGA(tipo, nome) if (!(p_##nome = (__typeof__(p_##nome))SDL_GL_GetProcAddress(#nome))) return false;
  FUNCOES(PEGA)
  const char* fonte[2] = { vert, frag };
  GLint bom = 0;
  programa = p_glCreateProgram();
  for (int k = 0; k < 2; k++) {
    GLuint s = p_glCreateShader(k ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
    p_glShaderSource(s, 1, &fonte[k], NULL);
    p_glCompileShader(s);
    p_glAttachShader(programa, s);
    p_glDeleteShader(s);
  }
  p_glLinkProgram(programa);
  p_glGetProgramiv(programa, GL_LINK_STATUS, &bom);
  if (!bom) return false;
  u_camera = p_glGetUniformLocation(programa, "camera");
  u_luz = p_glGetUniformLocation(programa, "luz");
  u_modo = p_glGetUniformLocation(programa, "modo");
  u_giro = p_glGetUniformLocation(programa, "giro");
  pronto = 1;
  return true;
}

static uint8_t* le(const char* nome, const char* fim, size_t* n) {
  char c[1200];
  snprintf(c, sizeof c, "%s/%s%s", pasta, nome, fim);
  return arq_le(c, n);
}
/* uma folha: NOME.png, se houver; senao NOME.mgt, a mesma imagem bem menor (jogo/ferramentas/junta_dados.py) */
static uint32_t* folha_le(const char* nome, int* l, int* a) {
  size_t n = 0;
  uint8_t* d = le(nome, ".png", &n);
  uint32_t* px = d ? png_le(d, n, l, a) : NULL;
  free(d);
  if (px || !(d = le(nome, ".mgt", &n))) return px;
  px = mgt_le(d, n, l, a);
  free(d);
  return px;
}

static void textura_nova(GLuint* t, int l, int a, const void* px, GLint perto, GLint longe) {
  if (!*t) p_glGenTextures(1, t);
  p_glBindTexture(GL_TEXTURE_2D, *t);
  p_glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
  p_glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, l, a, 0, GL_BGRA, GL_UNSIGNED_BYTE, px);
  p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, perto);
  p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, longe);
  p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

static void le_animacoes(const char* nome) {
  size_t nt = 0;
  n_anima = 0;
  char* texto = (char*)le(nome, ".ani", &nt);
  if (!texto) return;
  for (char* l = strtok(texto, "\r\n"); l && n_anima < ANIMA; l = strtok(NULL, "\r\n")) {
    Anima a = { 0 };
    if (sscanf(l, "roda %d %d %f %f %f", &a.de, &a.quantos, &a.x, &a.h, &a.lado) == 5) a.tipo = 'r';
    else if (sscanf(l, "fumaca %f %f %f", &a.x, &a.d, &a.h) == 3) a.tipo = 'f';
    else if (sscanf(l, "vapor %f %f %f", &a.x, &a.d, &a.h) == 3) a.tipo = 'v';
    else if (sscanf(l, "luz %f %f %f", &a.x, &a.d, &a.h) == 3) a.tipo = 'l';
    else if (sscanf(l, "chama %f %f %f", &a.x, &a.d, &a.h) == 3) a.tipo = 'c';
    else if (sscanf(l, "gelo %f %f %f", &a.x, &a.d, &a.h) == 3) a.tipo = 'g';
    else if (sscanf(l, "portao %f %f %f", &a.x, &a.d, &a.h) == 3) a.tipo = 'p';
    else continue;
    anima[n_anima++] = a;
  }
  free(texto);
  if (t_efeitos) return;
  int l2 = 0, a2 = 0;
  uint32_t* px = folha_le("efeitos", &l2, &a2);
  if (px && l2 == 1024 && a2 == 1024) textura_nova(&t_efeitos, l2, a2, px, GL_LINEAR, GL_LINEAR);
  free(px);
}

/* uma placa em pe em d, com o pedaco (u, v, lu, lv) da folha de efeitos, em pontos dela */
static void placa_efeito(float x0, float x1, float d, float h0, float h1, float u, float v, float lu, float lv) {
  float a = (u + 0.5f) / 1024, b = (u + lu - 0.5f) / 1024, c = (v + 0.5f) / 1024, e = (v + lv - 0.5f) / 1024;
  p_glTexCoord2f(a, c); p_glVertex3f(x0, d, h1); p_glTexCoord2f(b, c); p_glVertex3f(x1, d, h1);
  p_glTexCoord2f(b, e); p_glVertex3f(x1, d, h0); p_glTexCoord2f(a, e); p_glVertex3f(x0, d, h0);
}

static bool peca_grande; /* ha uma peca de 32 pontos na sala: o Esper do cristal */

static bool tem_gelo(void) {
  for (int i = 0; t_efeitos && i < n_anima; i++) if (anima[i].tipo == 'g') return true;
  return false;
}

/* o portao da mina: o jogo troca ladrilhos do mapa (x 29 a 2b, y 05 a 08) quando a equipe entra e quando Vicks o derruba. 1: de pe; menor que 1: caindo */
static float portao(uint32_t t, const uint8_t* w) {
  static uint32_t visto;                   /* o ultimo quadro com ele de pe */
  static bool ja;
  if (w[0x10000 + 7 * 256 + 0x2a] == 0x5b) { visto = t; ja = true; }
  uint32_t faz = (t - visto) & 0xff;              /* o contador do jogo volta a zero a cada 256 */
  if (ja && faz >= 30) ja = false;
  return ja ? 1 - (float)faz / 30 : 0;
}

static void desenha_efeitos(uint32_t t, const uint8_t* w) {
  if (!t_efeitos || !n_anima) return;
  p_glUniform1f(u_modo, 3);
  p_glBindTexture(GL_TEXTURE_2D, t_efeitos);
  p_glEnable(GL_BLEND); p_glDepthMask(GL_FALSE);
  p_glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
  for (int claro = 0; claro < 2; claro++) {
    p_glBlendFunc(GL_SRC_ALPHA, claro ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA);
    p_glBegin(GL_QUADS);
    for (int i = 0; i < n_anima; i++) {
      const Anima* a = &anima[i];
      if (claro != (a->tipo == 'l')) continue;
      if (a->tipo == 'f') { /* 16 quadros de 256 x 64, trocados aos poucos */
        uint32_t k = t / 6 + (uint32_t)i * 5;
        float m = (float)(t % 6) / 6;
        for (int j = 0; j < 2; j++) {
          uint32_t q = (k + (uint32_t)j) & 15;
          p_glColor4f(1, 1, 1, j ? m : 1 - m);
          placa_efeito(a->x - 3, a->x + 97, a->d, a->h - 5, a->h + 22, (float)(q % 4 * 256), (float)(q / 4 * 64), 256, 64);
        }
      } else if (a->tipo == 'v') {
        uint32_t q = (t / 6 + (uint32_t)i * 3) & 7;
        p_glColor4f(1, 1, 1, 1);
        placa_efeito(a->x - 3, a->x + 17, a->d, a->h - 6, a->h + 14, (float)(q * 64), 256, 64, 64);
      } else if (a->tipo == 'g') { /* o cristal de gelo na frente do Esper: so enquanto o Esper esta la */
        if (!peca_grande) continue;
        p_glColor4f(1, 1, 1, 1);
        placa_efeito(a->x - 18, a->x + 18, a->d, a->h + 10, a->h + 46, 320, 512, 480, 480); /* o Esper; o gelo vem por cima */
        placa_efeito(a->x - 26, a->x + 26, a->d, a->h, a->h + 70, 0, 512, 312, 420);
      } else if (a->tipo == 'p') { /* tomba para tras e some */
        float p = portao(t, w), deita = p * (2 - p);
        if (p <= 0) continue;
        p_glColor4f(1, 1, 1, p);
        placa_efeito(a->x, a->x + 64, a->d, a->h - 4 * deita, a->h + 60 * deita, 768, 448, 256, 256);
      } else if (a->tipo == 'c') { /* tocha: 8 quadros de 96 x 128, trocados aos poucos */
        uint32_t k = t / 5 + (uint32_t)i * 3;
        float m = (float)(t % 5) / 5;
        for (int j = 0; j < 2; j++) {
          p_glColor4f(1, 1, 1, j ? m : 1);
          placa_efeito(a->x - 6, a->x + 6, a->d + 4, a->h - 2, a->h + 14, (float)(192 + ((k + (uint32_t)j) & 7) * 96), 320, 96, 128);
        }
      } else if (a->tipo == 'l') { /* a chama cresce e diminui, como no original (volta de 48 quadros) */
        static const uint8_t passo[8] = { 90, 100, 84, 96, 88, 100, 82, 95 };
        uint32_t k = t / 6 + (uint32_t)i * 3;
        float m = (float)(t % 6) / 6, f = (passo[k & 7] * (1 - m) + passo[(k + 1) & 7] * m) / 100, r = 19 * f;
        p_glColor4f(1, 1, 1, f * 0.8f);
        placa_efeito(a->x - r, a->x + r, a->d + 3, a->h - r, a->h + r, 0, 320, 128, 128);
      }
    }
    p_glEnd();
  }
  p_glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
  p_glColor4f(1, 1, 1, 1);
  p_glDisable(GL_BLEND); p_glDepthMask(GL_TRUE);
}

/* chamada com o estado do OpenGL ja guardado */
static bool poe_sala(int q) {
  if (posta.qual == q) return posta.indices > 0;
  if (posta.vertices) { p_glDeleteBuffers(1, &posta.vertices); p_glDeleteBuffers(1, &posta.faces); }
  posta.vertices = posta.faces = 0; posta.qual = q; posta.indices = 0;
  size_t na = 0;
  free(alturas);
  alturas = le(salas[q].nome, ".alt", &na);
  if (alturas) {
    int32_t t[2] = { 0, 0 };
    if (na > 12) memcpy(t, alturas + 4, 8);
    if (na > 12 && !memcmp(alturas, "ALT1", 4) && t[0] > 0 && t[1] > 0 && t[0] < 4096 && t[1] < 4096 && na == 12 + (size_t)t[0] * (size_t)t[1]) { alt_l = t[0]; alt_a = t[1]; }
    else { free(alturas); alturas = NULL; }
  }
  size_t n = 0;
  Uint32 t0 = SDL_GetTicks();
  uint8_t* d = le(salas[q].nome, ".m3d", &n);
  int32_t c[6];
  int l = 0, a = 0;
  uint32_t* px = folha_le(salas[q].nome, &l, &a);
  bool bom = d && px && n >= 28 && !memcmp(d, "M3D1", 4);
  if (bom) {
    memcpy(c, d + 4, sizeof c);
    bom = c[0] > 0 && c[1] > 0 && c[0] < 2000000 && c[1] < 6000000 && n == 28 + (size_t)c[0] * 20 + (size_t)c[1] * 4;
  }
  if (bom) {
    posta.l = c[2]; posta.a = c[3]; posta.x0 = c[4]; posta.y0 = c[5];
    p_glGenBuffers(1, &posta.vertices);
    p_glBindBuffer(GL_ARRAY_BUFFER, posta.vertices);
    p_glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)c[0] * 20, d + 28, GL_STATIC_DRAW);
    p_glGenBuffers(1, &posta.faces);
    p_glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, posta.faces);
    p_glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)c[1] * 4, d + 28 + (size_t)c[0] * 20, GL_STATIC_DRAW);
    textura_nova(&posta.textura, l, a, px, GL_LINEAR, GL_LINEAR_MIPMAP_LINEAR);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 3); /* as ilhas da textura ficam perto umas das outras */
    p_glGenerateMipmap(GL_TEXTURE_2D);
    posta.indices = c[1];
    le_animacoes(salas[q].nome);
    fixos = c[1];
    for (int i = 0; i < n_anima; i++) if (anima[i].tipo == 'r') {
      if (anima[i].de < 0 || anima[i].quantos < 0 || anima[i].de > c[1] || anima[i].quantos > c[1] - anima[i].de) anima[i].tipo = 0;
      else if (anima[i].de < fixos) fixos = anima[i].de;
    }
    if (getenv("MAGITEK_TEMPO")) printf("sala %s: %u ms para carregar\n", salas[q].nome, SDL_GetTicks() - t0);
  } else fprintf(stderr, "sala 3D: %s nao serve\n", salas[q].nome);
  free(d); free(px);
  return bom;
}

static bool poe_alvo(int l, int a) {
  if (fb && fb_l == l && fb_a == a) return true;
  if (!fb) { p_glGenFramebuffers(1, &fb); p_glGenFramebuffers(1, &fb_liso); p_glGenRenderbuffers(1, &r_cor); p_glGenRenderbuffers(1, &r_fundo); }
  fb_l = l; fb_a = a;
  GLint max = 0;
  p_glGetIntegerv(GL_MAX_SAMPLES, &max);
  if (max > 4) max = 4;
  p_glBindRenderbuffer(GL_RENDERBUFFER, r_cor);
  p_glRenderbufferStorageMultisample(GL_RENDERBUFFER, max, GL_RGBA8, l, a);
  p_glBindRenderbuffer(GL_RENDERBUFFER, r_fundo);
  p_glRenderbufferStorageMultisample(GL_RENDERBUFFER, max, GL_DEPTH_COMPONENT24, l, a);
  p_glBindRenderbuffer(GL_RENDERBUFFER, 0);
  p_glBindFramebuffer(GL_FRAMEBUFFER, fb);
  p_glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, r_cor);
  p_glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, r_fundo);
  bool bom = p_glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
  textura_nova(&t_liso, l, a, NULL, GL_LINEAR, GL_LINEAR);
  p_glBindFramebuffer(GL_FRAMEBUFFER, fb_liso);
  p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t_liso, 0);
  if (!bom || p_glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) { pronto = -1; return false; }
  return true;
}

/* ---- as pessoas ---- */
typedef struct { float x, d, sobra; int cela, folha, coluna, linha; } Pessoa;

/* Pessoas em alta definicao: folhas pessoa-NOME.png (sprites_gemini.py), 3 colunas (parado, passo A, passo B) x 4 linhas (frente, costas, esquerda,
   direita), quadros de FQ pontos, FP por ponto do jogo, pe na linha FE. Quem nao tem folha, ou esta numa pose que ela nao tem, sai como no original. */
#define FQ 256
#define FP 8
#define FE 252
static const struct { uint8_t desenho, cores, armadura; char nome[28]; } folhas[] = {
  { 0x00, 2, 1, "pessoa-terra-armadura" }, { 0x0e, 1, 1, "pessoa-soldado-armadura" }, { 0x00, 2, 0, "pessoa-terra" }, { 0x34, 1, 0, "pessoa-guarda" }, { 0x33, 4, 0, "pessoa-fera" },
  { 0x34, 0, 0, "pessoa-guarda-mina" }, { 0x19, 4, 0, "pessoa-cachorro" }, { 0x17, 0, 0, "pessoa-idoso" }, { 0x18, 1, 0, "pessoa-rapaz" }, { 0x31, 3, 0, "pessoa-bandana" },
  { 0x1b, 1, 0, "pessoa-casaco" }, { 0x15, 3, 0, "pessoa-general" }, { 0x6f, 6, 2, "pessoa-salvar" } }; /* armadura 2: o ponto de salvar, 4 x 4 quadros em volta (ponto_salvar.py) */
#define FOLHAS ((int)(sizeof folhas / sizeof *folhas))
static GLuint t_folha[FOLHAS];
static int8_t folha_lida[FOLHAS];           /* 0: ainda nao, 1: pronta, -1: nao ha */

static bool le_folha(int i) {
  if (folha_lida[i]) return folha_lida[i] > 0;
  int l = 0, a = 0;
  uint32_t* px = folha_le(folhas[i].nome, &l, &a);
 
  folha_lida[i] = -1;
  if (px && l == (folhas[i].armadura == 2 ? 4 : 3) * FQ && a == 4 * FQ) {
    textura_nova(&t_folha[i], l, a, px, GL_LINEAR, GL_LINEAR_MIPMAP_LINEAR);
    p_glGenerateMipmap(GL_TEXTURE_2D);
    folha_lida[i] = 1;
  }
  free(px);
  return folha_lida[i] > 0;
}

/* acha a folha e o quadro da pessoa o, pela ficha dela na memoria do jogo */
static bool acha_folha(const uint8_t* w, int o, Pessoa* p) {
  static const uint8_t lado_linha[4] = { 1, 3, 0, 2 };   /* $087F: 0 costas, 1 direita, 2 frente, 3 esquerda */
  static const uint8_t passo[4] = { 0, 1, 0, 2 };        /* parado, passo, parado, o outro passo */
  int monta = w[0x868 + o] & 0x60;
  if (w[0x879 + o] == folhas[FOLHAS - 1].desenho && (w[0x876 + o] & 0x3f) >= 0x32 && le_folha(FOLHAS - 1)) {
    int c = par(w + 0x45) / 4 % 16;
    p->folha = FOLHAS - 1; p->coluna = c % 4; p->linha = c / 4;
    return true;
  }
  if ((w[0x868 + o] & 0xe0) == 0x80 || w[0x88c + o] & 0x20) return false;
  if (monta && (monta != 0x40 || !(w[0x868 + o] & 0x80))) return false;
  for (int i = 0; i < FOLHAS; i++) {
    if (folhas[i].desenho != w[0x879 + o] || folhas[i].cores != (w[0x880 + o] >> 1 & 7) || folhas[i].armadura != (monta == 0x40) || !le_folha(i)) continue;
    int c, q = w[0x876 + o] & 0x3f;
    if (monta) { /* o passo da armadura sai da posicao, como no original */
      p->linha = lado_linha[w[0x87f + o] & 3];
      c = passo[(par(w + 0x871 + o) ? w[0x86a + o] : w[0x86d + o]) >> 3 & 1 ? (par(w + 0x871 + o) ? w[0x86a + o] : w[0x86d + o]) >> 3 & 3 : 0];
    } else {
      static const uint8_t coluna[9] = { 1, 0, 2, 1, 0, 2, 1, 0, 2 };
      if (q > 8 && !folhas[i].desenho) return false; /* a Terra tem poses de cena, ainda sem folha */
      if (q > 8) q = w[0x87f + o] == 0 ? 4 : w[0x87f + o] == 2 ? 1 : 7;
      c = coluna[q];
      p->linha = q < 3 ? 0 : q < 6 ? 1 : (w[0x876 + o] & 0x3f) > 8 ? w[0x87f + o] == 1 ? 3 : 2 : w[0x876 + o] & 0x40 ? 3 : 2;
    }
    p->coluna = c; p->folha = i;
    return true;
  }
  return false;
}

static uint32_t cartela[CARTELA * CARTELA];

/* Uma de cada vez: a rotina do proprio jogo, numa copia da memoria em que so ela esta na lista e a camera a segue. */
static int pega_pessoas(const Console* s, Pessoa* p) {
  static Faixa f;
  static uint16_t lista[256];
  static uint8_t alto[32];
  const uint8_t* w = s->ram;
  const Video* v = &s->video;
  int n = 0;
  memset(cartela, 0, sizeof cartela);
  peca_grande = false;
  for (int i = 0; i < w[0xdd] && i < 2 * PESSOAS && n < PESSOAS; i += 2) {
    int o = par(w + 0x803 + i), em = o;
    if (o > 0x7b0 || !(w[0x867 + o] & 0x80)) continue;
    bool coisa = (w[0x868 + o] & 0xe0) == 0x80;
    if (coisa && w[0x88b + o] & 2) em = par(w + 0x799 + 2 * ((w[0x88a + o] & 0x1f) + 0x10));
    if (em > 0x7b0) continue;
    int x = par(w + 0x86a + em), y = par(w + 0x86d + em);
    campo_so_um(w, s->rom, o, x - 112, y - 112, lista, alto);
    bool tem = false;
    uint32_t* cela = cartela + (n / 5) * CELA * CARTELA + (n % 5) * CELA;
    for (int j = 0; j < CELA; j++) {
      memset(f.cor, 0, CELA * sizeof *f.cor);
      for (int k = 127; k >= 0; k--) if ((lista[2 * k] >> 8) < 0xef) video_figura(v, lista, alto, 0, k, j + 64, 72, CELA, &f);
      for (int k = 0; k < CELA; k++) if (f.cor[k]) {
        unsigned c = v->cores[f.cor[k] & 255], r = c & 31, g = c >> 5 & 31, b = c >> 10 & 31;
        cela[j * CARTELA + k] = 0xff000000u | (r << 3 | r >> 2) << 16 | (g << 3 | g >> 2) << 8 | (b << 3 | b >> 2);
        tem = true;
      }
    }
    if (!tem) continue;
    if (coisa && w[0x87c + o] & 0x20) {
      peca_grande = true;
      if (tem_gelo()) continue; /* o Esper em alta definicao entra no lugar dela, dentro do cristal */
    }
    bool montado = !coisa && !(w[0x88c + o] & 0x20) && (w[0x868 + o] & 0x60);
    p[n] = (Pessoa){ (float)(x + 8), (float)(y + (montado ? 8 : 16)), montado ? 8.0f : 0, n, -1, 0, 0 };
    if (!acha_folha(w, o, &p[n]) && getenv("MAGITEK_FALTA")) { /* so para conferir: diz quem ainda sai com o desenho original */
      static uint32_t ditos[256];
      static int n_ditos;
      uint32_t id = (uint32_t)(w[0x879 + o] | w[0x876 + o] << 8 | (w[0x880 + o] >> 1 & 7) << 16 | (w[0x868 + o] & 0xe0) << 16);
      int k = 0;
      while (k < n_ditos && ditos[k] != id) k++;
      if (k == n_ditos && k < 256) { ditos[n_ditos++] = id; printf("falta: mapa %d desenho %02x cores %d pose %02x tipo %02x objeto %d\n", par(w + 0x1f64) & 0x1ff, id & 255, id >> 16 & 7, id >> 8 & 255, id >> 16 & 0xe0, o / 0x29); }
    }
    n++;
  }
  return n;
}

/* altura do piso no ponto (x, linha do desenho) do recorte */
static float altura(float x, float y) {
  if (!alturas) return 0;
  float a = (x - 2) / 4, b = (y - 2) / 4;
  if (a < 0) a = 0;
  if (b < 0) b = 0;
  if (a > (float)(alt_l - 1)) a = (float)(alt_l - 1);
  if (b > (float)(alt_a - 1)) b = (float)(alt_a - 1);
  int i = (int)a, j = (int)b, i1 = i + 1 < alt_l ? i + 1 : i, j1 = j + 1 < alt_a ? j + 1 : j;
  const uint8_t* q = alturas + 12;
  float u = a - (float)i, v = b - (float)j, c[4] = { q[j * alt_l + i], q[j * alt_l + i1], q[j1 * alt_l + i], q[j1 * alt_l + i1] };
  for (int k = 0; k < 4; k++) if (c[k] > 254) c[k] = 0; /* 255: sem piso */
  return ((c[0] * (1 - u) + c[1] * u) * (1 - v) + (c[2] * (1 - u) + c[3] * u) * v) / 2;
}

/* 1: no piso; 0: na passagem escura das cavernas, onde o original esconde a pessoa. Entre os dois ela entra na sombra aos poucos */
static float no_piso(float x, float y) {
  if (!alturas) return 1;
  int soma = 0;
  for (int k = -3; k <= 3; k++) {
    int i = (int)(x / 4), j = (int)((y + (float)k * 4) / 4);
    if (i < 0 || j < 0 || i >= alt_l || j >= alt_a) continue;
    soma += alturas[12 + j * alt_l + i] != 255;
  }
  return soma >= 4 ? 1 : (float)soma / 4;
}

/* as pessoas em alta definicao, de tras para a frente, com a sombra no chao */
static void desenha_folhas(const Pessoa* p, int n) {
  int ordem[PESSOAS], m = 0;
  for (int i = 0; i < n; i++) if (p[i].folha >= 0) {
    int k = m++;
    while (k && p[ordem[k - 1]].d > p[i].d) { ordem[k] = ordem[k - 1]; k--; }
    ordem[k] = i;
  }
  if (!m) return;
  if (!t_sombra) {
    static uint32_t px[64 * 64];
    for (int j = 0; j < 64; j++) for (int i = 0; i < 64; i++) {
      float a = ((float)i - 31.5f) / 31, b = ((float)j - 31.5f) / 31, r = 1 - a * a - b * b;
      px[j * 64 + i] = (uint32_t)(r > 0 ? 130 * (r > .5f ? 1 : r * 2) : 0) << 24;
    }
    textura_nova(&t_sombra, 64, 64, px, GL_LINEAR, GL_LINEAR);
  }
  p_glEnable(GL_BLEND); p_glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  p_glUniform1f(u_modo, 4);
  for (int k = 0; k < m; k++) {
    const Pessoa* q = &p[ordem[k]];
    float x = q->x - (float)posta.x0, d = q->d - (float)posta.y0 + 1, piso = altura(x, d - 2), claro = no_piso(x, d - 2);
    if (claro <= 0) continue;
    d += piso;
    if (folhas[q->folha].armadura == 2) {   /* a estrela flutua no meio da casa dela */
      float u = (float)q->coluna / 4, v = (float)q->linha / 4, r = 11, h = piso + 9;
      p_glColor4f(claro, claro, claro, 1);
      p_glBindTexture(GL_TEXTURE_2D, t_folha[q->folha]);
      p_glBegin(GL_QUADS);
      p_glTexCoord2f(u, v); p_glVertex3f(x - r, d, h + r); p_glTexCoord2f(u + .25f, v); p_glVertex3f(x + r, d, h + r);
      p_glTexCoord2f(u + .25f, v + .25f); p_glVertex3f(x + r, d, h - r); p_glTexCoord2f(u, v + .25f); p_glVertex3f(x - r, d, h - r);
      p_glEnd();
      continue;
    }
    float larga = folhas[q->folha].armadura ? 13 : 8, funda = larga * .32f;
    p_glColor4f(claro, claro, claro, 1);
    p_glBindTexture(GL_TEXTURE_2D, t_sombra);
    p_glDepthMask(GL_FALSE);
    p_glBegin(GL_QUADS);   /* em pe junto do chao: a sombra passa um pouco abaixo da linha do pe, entao fica um nada a frente do piso */
    p_glTexCoord2f(0, 0); p_glVertex3f(x - larga, d + funda, piso + 2 * funda - 1); p_glTexCoord2f(1, 0); p_glVertex3f(x + larga, d + funda, piso + 2 * funda - 1);
    p_glTexCoord2f(1, 1); p_glVertex3f(x + larga, d + funda, piso - 1); p_glTexCoord2f(0, 1); p_glVertex3f(x - larga, d + funda, piso - 1);
    p_glEnd();
    p_glDepthMask(GL_TRUE);
    float u = (float)q->coluna / 3, v = (float)q->linha / 4, h1 = (float)FE / FP + piso, h0 = h1 - (float)FQ / FP, mx = (float)FQ / FP / 2;
    p_glBindTexture(GL_TEXTURE_2D, t_folha[q->folha]);
    p_glBegin(GL_QUADS);
    p_glTexCoord2f(u, v); p_glVertex3f(x - mx, d, h1); p_glTexCoord2f(u + 1.0f / 3, v); p_glVertex3f(x + mx, d, h1);
    p_glTexCoord2f(u + 1.0f / 3, v + .25f); p_glVertex3f(x + mx, d, h0); p_glTexCoord2f(u, v + .25f); p_glVertex3f(x - mx, d, h0);
    p_glEnd();
  }
  p_glDisable(GL_BLEND);
}

bool sala3d_desenha(const Console* s) {
  const uint8_t* w = s->ram;
  if (!modo_magitek || !n_salas || w[0x1500] != 0x5c || w[0x1503] != 0xc0) return false;
  const char* outra = getenv("MAGITEK_SALA"); /* so para conferir uma sala sem andar ate ela */
  int q = qual_sala(outra ? atoi(outra) : par(w + 0x1f64) & 0x1ff);
  if (q < 0 || !inicia()) return false;
  SDL_Renderer* R = tela_quem_desenha();
  int l, a;
  SDL_GetRendererOutputSize(R, &l, &a);
  if (l < 16 || a < 16) return false;
  GLint antes_fb = 0;
  SDL_RenderFlush(R);
  p_glGetIntegerv(GL_FRAMEBUFFER_BINDING, &antes_fb);
  p_glPushAttrib(GL_ALL_ATTRIB_BITS);
  p_glPushClientAttrib(GL_CLIENT_ALL_ATTRIB_BITS);
  GLint antes_prog = 0, antes_v = 0, antes_i = 0;
  p_glGetIntegerv(GL_CURRENT_PROGRAM, &antes_prog);
  p_glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &antes_v);
  p_glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &antes_i);
  p_glActiveTexture(GL_TEXTURE0);
  bool bom = poe_sala(q) && poe_alvo(l, a);
  /* a camera do jogo: o ponto do mapa no meio da tela dele */
  float cx = (float)((int16_t)par(w + 0x5c) + 120), cd = (float)((int16_t)par(w + 0x60) + 113);
  const char* teste = getenv("MAGITEK_CAMERA"); /* so para conferir a sala: x,linha */
  if (teste) sscanf(teste, "%f,%f", &cx, &cd);
  if (bom && (cd < (float)posta.y0 || cd > (float)(posta.y0 + posta.a) || cx < (float)posta.x0 || cx > (float)(posta.x0 + posta.l))) bom = false;
  if (bom) {
    static Pessoa p[PESSOAS];
    int n = pega_pessoas(s, p);
    const char* guarda = getenv("MAGITEK_CARTELA"); /* so para conferir: grava as pessoas de cada quadro, uma atras da outra */
    if (guarda && n) {
      FILE* g = fopen(guarda, "ab");
      if (g) { fwrite(cartela, sizeof cartela, 1, g); fclose(g); }
    }
    float va = (TELA_A - 16) / 2.0f, vl = va * (float)l / (float)a * 6 / 7; /* 6/7: o original mostra 256 x 224 em 4:3, com o ponto mais largo que alto */
    p_glDisable(GL_BLEND); p_glDisable(GL_SCISSOR_TEST); p_glDisable(GL_CULL_FACE); p_glDisable(GL_STENCIL_TEST); p_glDisable(GL_ALPHA_TEST);
    p_glEnable(GL_DEPTH_TEST); p_glDepthFunc(GL_LEQUAL); p_glDepthMask(GL_TRUE); p_glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    p_glBindFramebuffer(GL_FRAMEBUFFER, fb);
    p_glViewport(0, 0, l, a);
    p_glClearColor(0, 0, 0, 1);
    p_glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    p_glUseProgram(programa);
    p_glUniform4f(u_camera, cx - (float)posta.x0, cd - (float)posta.y0, vl, va);
    p_glUniform1f(u_luz, (float)nucleo_brilho / 15);
    p_glUniform1f(u_modo, 0);
    p_glBindTexture(GL_TEXTURE_2D, posta.textura);
    p_glBindBuffer(GL_ARRAY_BUFFER, posta.vertices);
    p_glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, posta.faces);
    p_glDisableClientState(GL_COLOR_ARRAY);
    p_glEnableClientState(GL_VERTEX_ARRAY); p_glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    p_glVertexPointer(3, GL_FLOAT, 20, (void*)0);
    p_glTexCoordPointer(2, GL_FLOAT, 20, (void*)12);
    uint32_t tempo = (uint32_t)par(w + 0x45); /* o contador de quadros do proprio jogo: para quando ele para */
    p_glUniform4f(u_giro, 0, 0, 0, 1);
    p_glDrawElements(GL_TRIANGLES, fixos, GL_UNSIGNED_INT, (void*)0);
    for (int i = 0; i < n_anima; i++) if (anima[i].tipo == 'r') { /* um raio (45 graus) a cada 16 quadros, o ritmo do original */
      float g = (float)(tempo % 128) * 6.2831853f / 128 * anima[i].lado;
      p_glUniform4f(u_giro, anima[i].x, anima[i].h, SDL_sinf(g), SDL_cosf(g));
      p_glDrawElements(GL_TRIANGLES, anima[i].quantos, GL_UNSIGNED_INT, (void*)((size_t)anima[i].de * 4));
    }
    p_glUniform4f(u_giro, 0, 0, 0, 1);
    p_glDisableClientState(GL_VERTEX_ARRAY); p_glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    p_glBindBuffer(GL_ARRAY_BUFFER, 0); p_glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    /* cada pessoa e uma placa em pe na linha do pe dela */
    p_glUniform1f(u_modo, 1);
    textura_nova(&t_pessoas, CARTELA, CARTELA, cartela, GL_NEAREST, GL_NEAREST);
    p_glBegin(GL_QUADS);
    for (int i = 0; i < n; i++) {
      float x = p[i].x - (float)posta.x0, d = p[i].d - (float)posta.y0 + 1, piso = altura(x, d - 2), h1 = (float)PE + 1 - p[i].sobra + piso, h0 = h1 - CELA;
      float claro = no_piso(x, d - 2);
      if (claro <= 0) continue;
      if (p[i].folha >= 0) continue;
      p_glColor4f(claro, claro, claro, 1);
      d += piso;
      float u = (float)(p[i].cela % 5 * CELA) / CARTELA, t = (float)(p[i].cela / 5 * CELA) / CARTELA, c = (float)CELA / CARTELA;
      p_glTexCoord2f(u, t); p_glVertex3f(x - MEIO_X, d, h1);
      p_glTexCoord2f(u + c, t); p_glVertex3f(x + MEIO_X, d, h1);
      p_glTexCoord2f(u + c, t + c); p_glVertex3f(x + MEIO_X, d, h0);
      p_glTexCoord2f(u, t + c); p_glVertex3f(x - MEIO_X, d, h0);
    }
    p_glEnd();
    desenha_folhas(p, n);
    p_glColor4f(1, 1, 1, 1);
    desenha_efeitos(tempo, w);
    p_glBindFramebuffer(GL_READ_FRAMEBUFFER, fb);
    p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fb_liso);
    p_glBlitFramebuffer(0, 0, l, a, 0, 0, l, a, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    p_glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)antes_fb);
    p_glDisable(GL_DEPTH_TEST);
    p_glUniform1f(u_modo, 2); p_glUniform1f(u_luz, 1);
    p_glBindTexture(GL_TEXTURE_2D, t_liso);
    p_glBegin(GL_QUADS);
    p_glTexCoord2f(0, 0); p_glVertex3f(-1, -1, 0); p_glTexCoord2f(1, 0); p_glVertex3f(1, -1, 0);
    p_glTexCoord2f(1, 1); p_glVertex3f(1, 1, 0); p_glTexCoord2f(0, 1); p_glVertex3f(-1, 1, 0);
    p_glEnd();
  }
  p_glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)antes_fb);
  p_glBindBuffer(GL_ARRAY_BUFFER, (GLuint)antes_v); p_glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, (GLuint)antes_i);
  p_glUseProgram((GLuint)antes_prog);
  p_glPopClientAttrib();
  p_glPopAttrib();
  return bom;
}
