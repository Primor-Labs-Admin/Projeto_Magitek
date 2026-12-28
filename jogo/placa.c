#include "placa.h"
#include <SDL_opengl.h>
#include <string.h>
#include "filtro.h"

#define FUNCOES(F) \
  F(PFNGLCREATESHADERPROC, glCreateShader) F(PFNGLSHADERSOURCEPROC, glShaderSource) F(PFNGLCOMPILESHADERPROC, glCompileShader) \
  F(PFNGLCREATEPROGRAMPROC, glCreateProgram) F(PFNGLATTACHSHADERPROC, glAttachShader) F(PFNGLLINKPROGRAMPROC, glLinkProgram) \
  F(PFNGLDELETESHADERPROC, glDeleteShader) F(PFNGLGETPROGRAMIVPROC, glGetProgramiv) F(PFNGLUSEPROGRAMPROC, glUseProgram) \
  F(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) F(PFNGLUNIFORM2FPROC, glUniform2f) \
  F(PFNGLUNIFORMMATRIX3FVPROC, glUniformMatrix3fv) \
  F(void (APIENTRY*)(GLbitfield), glPushAttrib) F(void (APIENTRY*)(void), glPopAttrib) F(void (APIENTRY*)(GLenum), glDisable) \
  F(void (APIENTRY*)(GLint, GLint, GLsizei, GLsizei), glViewport) F(void (APIENTRY*)(GLenum), glBegin) F(void (APIENTRY*)(void), glEnd) \
  F(void (APIENTRY*)(GLfloat, GLfloat), glVertex2f) F(void (APIENTRY*)(GLfloat, GLfloat), glTexCoord2f) \
  F(void (APIENTRY*)(GLenum, GLint*), glGetIntegerv) F(const GLubyte* (APIENTRY*)(GLenum), glGetString)
#define DECLARA(tipo, nome) static __typeof__((tipo)0) p_##nome;
FUNCOES(DECLARA)

static SDL_Renderer* R;
static GLuint programa[N_SOMBRAS];
static GLint u_tamanho[N_SOMBRAS], u_matriz;

static const char vertice[] = "varying vec2 onde; void main() { gl_Position = vec4(gl_Vertex.xy, 0.0, 1.0); onde = gl_MultiTexCoord0.xy; }";
/* onde: em pontos da imagem de origem */
static const char cabeca[] = "varying vec2 onde; uniform sampler2D t; uniform vec2 tamanho; vec3 ponto(vec2 p) { return texture2D(t, (p + 0.5) / tamanho).rgb; }\n";
static const char* const corpo[N_SOMBRAS] = {
  "uniform mat3 matriz; void main() { gl_FragColor = vec4(clamp(matriz * ponto(floor(onde)), 0.0, 1.0), 1.0); }",
  /* filtro_contorno(): a imagem dobrada duas vezes; aqui, cada ponto da segunda calcula os vizinhos dele na primeira */
  "vec3 dobro(vec2 p) {\n"
  "  p = clamp(p, vec2(0.0), 2.0 * tamanho - 1.0);\n"
  "  vec2 m = floor(p / 2.0), canto = p - 2.0 * m;\n"
  "  vec3 b = ponto(m - vec2(0.0, 1.0)), h = ponto(m + vec2(0.0, 1.0)), e = ponto(m - vec2(1.0, 0.0)), d = ponto(m + vec2(1.0, 0.0));\n"
  "  vec3 v = canto.y < 0.5 ? b : h, l = canto.x < 0.5 ? e : d;\n"
  "  return b != h && e != d && v == l ? l : ponto(m);\n"
  "}\n"
  "void main() {\n"
  "  vec2 p = floor(onde * 4.0), m = floor(p / 2.0), canto = p - 2.0 * m;\n"
  "  vec3 b = dobro(m - vec2(0.0, 1.0)), h = dobro(m + vec2(0.0, 1.0)), e = dobro(m - vec2(1.0, 0.0)), d = dobro(m + vec2(1.0, 0.0));\n"
  "  vec3 v = canto.y < 0.5 ? b : h, l = canto.x < 0.5 ? e : d;\n"
  "  gl_FragColor = vec4(b != h && e != d && v == l ? l : dobro(m), 1.0);\n"
  "}" };

static GLuint monta(const char* frag) {
  const char* fonte[2][2] = { { "", vertice }, { cabeca, frag } };
  GLuint p = p_glCreateProgram();
  GLint bom = 0;
  for (int i = 0; i < 2; i++) {
    GLuint s = p_glCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
    p_glShaderSource(s, 2, fonte[i], NULL);
    p_glCompileShader(s);
    p_glAttachShader(p, s);
    p_glDeleteShader(s);
  }
  p_glLinkProgram(p);
  p_glGetProgramiv(p, GL_LINK_STATUS, &bom);
  return bom ? p : 0;
}

static bool e_opengl(SDL_Renderer* r) { SDL_RendererInfo i; return !SDL_GetRendererInfo(r, &i) && !strcmp(i.name, "opengl"); }

const char* placa_nome(SDL_Renderer* r) {
  if (!e_opengl(r)) return NULL;
  if (!p_glGetString) p_glGetString = (__typeof__(p_glGetString))SDL_GL_GetProcAddress("glGetString");
  return p_glGetString ? (const char*)p_glGetString(GL_RENDERER) : NULL;
}

bool placa_inicia(SDL_Renderer* r) {
  if (!e_opengl(r)) return false;
#define PEGA(tipo, nome) if (!(p_##nome = (__typeof__(p_##nome))SDL_GL_GetProcAddress(#nome))) return false;
  FUNCOES(PEGA)
  SDL_RenderFlush(r);
  for (int i = 0; i < N_SOMBRAS; i++) {
    if (!(programa[i] = monta(corpo[i]))) return false;
    u_tamanho[i] = p_glGetUniformLocation(programa[i], "tamanho");
  }
  u_matriz = p_glGetUniformLocation(programa[S_CORES], "matriz");
  R = r;
  return true;
}

void placa_passa(int qual, SDL_Texture* de, const SDL_Rect* o, SDL_Texture* para, const SDL_Rect* d) {
  int l, a, pl, pa;
  float tl, ta;
  GLint antes = 0;
  SDL_Texture* volta = SDL_GetRenderTarget(R);
  SDL_QueryTexture(de, NULL, NULL, &l, &a);
  SDL_QueryTexture(para, NULL, NULL, &pl, &pa);
  const SDL_Rect tudo = { 0, 0, l, a }, alvo = { 0, 0, pl, pa };
  if (!o) o = &tudo;
  if (!d) d = &alvo;
  SDL_SetRenderTarget(R, para);
  SDL_SetTextureScaleMode(de, SDL_ScaleModeNearest);
  SDL_RenderFlush(R);
  if (!SDL_GL_BindTexture(de, &tl, &ta)) {
    /* tudo o que muda aqui volta ao que era: o SDL lembra como deixou o OpenGL */
    p_glPushAttrib(GL_ALL_ATTRIB_BITS);
    p_glGetIntegerv(GL_CURRENT_PROGRAM, &antes);
    p_glDisable(GL_BLEND); p_glDisable(GL_SCISSOR_TEST); p_glDisable(GL_CULL_FACE);
    p_glViewport(d->x, d->y, d->w, d->h);
    p_glUseProgram(programa[qual]);
    p_glUniform2f(u_tamanho[qual], (float)l, (float)a);
    if (qual == S_CORES) { float m[9]; filtro_matriz(m); p_glUniformMatrix3fv(u_matriz, 1, GL_FALSE, m); }
    float x0 = (float)o->x, y0 = (float)o->y, x1 = x0 + (float)o->w, y1 = y0 + (float)o->h;
    p_glBegin(GL_TRIANGLE_STRIP);
    p_glTexCoord2f(x0, y0); p_glVertex2f(-1, -1); p_glTexCoord2f(x1, y0); p_glVertex2f(1, -1);
    p_glTexCoord2f(x0, y1); p_glVertex2f(-1, 1); p_glTexCoord2f(x1, y1); p_glVertex2f(1, 1);
    p_glEnd();
    p_glUseProgram((GLuint)antes);
    p_glPopAttrib();
    SDL_GL_UnbindTexture(de);
  }
  SDL_SetRenderTarget(R, volta);
}
