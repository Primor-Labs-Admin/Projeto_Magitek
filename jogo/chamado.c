#include "chamado.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "envio.h"
#include "nucleo.h"
#include "tela.h"
#include "build/versao.h"

/* ---- o formulario do canal ----
 * Estes numeros mudam se uma pergunta for apagada e recriada no formulario. Aqui so entra o endereco publico. */
#ifndef FORMULARIO /* o programa de teste e montado com outro, para nem conter o de verdade */
#define FORMULARIO "https://docs.google.com/forms/d/e/1FAIpQLScNBmVo8Fjp4-NdSiTkD9Cwpil22WdODYInx9wR3gnjDIMZFQ/"
#endif
#define F_PROJETO "entry.1635085587"
#define F_TIPO "entry.1318057612"
#define F_VERSAO "entry.689280065"
#define F_SISTEMA "entry.867248565"
#define F_REPETIR "entry.2133763396"
#define F_TITULO "entry.3489572"
#define F_DESCRICAO "entry.2046803998"
#define F_APELIDO "entry.216322668"
#define PROJETO "Magitek"
#define RECEBIDO "Chamado recebido"

static const char* const tipos[4] = { "Relatar um bug", "Sugerir uma alteração", "Pedir uma inclusão", "Outro assunto" };
#define EXPLICA "Achou um bug ou tem uma ideia? Escreva aqui. Todos são lidos, mas nem tudo poderá ser feito."

/* ---- o que foi escrito: fica na memoria ate o envio dar certo ---- */

enum { TITULO_, DESCRICAO, REPETIR, APELIDO, CAMPOS };
static const struct { const char* nome; int limite; bool linhas; } campo[CAMPOS] = {
  { "Título", 100, false }, { "Descrição", 2000, true }, { "Como repetir o erro", 1500, true }, { "Apelido (opcional)", 40, false } };
typedef struct { char t[2000 * 3 + 1]; int n, cursor, topo; } Texto; /* n e cursor em bytes; topo: a primeira linha a vista */
static Texto texto[CAMPOS];
static int tipo;

enum { C_TIPO, C_ENVIAR = 1 + CAMPOS, C_NAVEGADOR, C_VOLTAR, PARADAS }; /* entre eles, os campos */
static bool aberto, enviando, teclado, maiuscula, havia_texto;
static int foco, segura, cursor_antes, tecla_l, tecla_c;
static uint32_t antes, pisca;
static float entra;
static const char* mensagem;
static Cor cor_mensagem;

const char* chamado_versao(void) { return !*VERSAO_PROGRAMA || !strcmp(VERSAO_PROGRAMA, "0.0.0") ? "não sei" : VERSAO_PROGRAMA; }

static const char* sistema(void) {
#if defined(_WIN32)
  return "Windows";
#elif defined(__ANDROID__)
  return "Android";
#elif defined(__linux__)
  static const char* qual;
  if (qual) return qual;
  const char* s = getenv("SteamDeck");
  char m[40] = "";
  FILE* f = fopen("/sys/devices/virtual/dmi/id/product_name", "r");
  if (f) { if (!fgets(m, sizeof m, f)) *m = 0; fclose(f); }
  return qual = (s && !strcmp(s, "1")) || !strncmp(m, "Jupiter", 7) || !strncmp(m, "Galileo", 7) ? "Steam Deck" : "Linux";
#else
  return "Não sei";
#endif
}

/* ---- letras ---- */

/* a letra seguinte em UTF-8 e o seu tamanho; 0 se os bytes nao formam uma letra */
static int letra(const char* s, uint32_t* cp) {
  const unsigned char* u = (const unsigned char*)s;
  int n = u[0] < 0x80 ? 1 : u[0] >= 0xc2 && u[0] < 0xe0 ? 2 : (u[0] & 0xf0) == 0xe0 ? 3 : u[0] >= 0xf0 && u[0] < 0xf5 ? 4 : 0;
  if (!u[0] || !n) return 0;
  uint32_t c = n == 1 ? u[0] : u[0] & (0x7f >> n);
  for (int i = 1; i < n; i++) { if ((u[i] & 0xc0) != 0x80) return 0; c = c << 6 | (u[i] & 0x3f); }
  if ((n == 3 && (c < 0x800 || (c >= 0xd800 && c < 0xe000))) || (n == 4 && (c < 0x10000 || c > 0x10ffff))) return 0;
  *cp = c;
  return n;
}

static int conta(const char* s) { /* como o formulario conta: figuras (emoji) valem duas */
  int k = 0, n;
  uint32_t c;
  while ((n = letra(s, &c))) { k += c > 0xffff ? 2 : 1; s += n; }
  return k;
}

static void insere(int i, const char* s) {
  Texto* t = &texto[i];
  int cabe = campo[i].limite - conta(t->t), n;
  uint32_t c;
  for (; *s; s += n ? n : 1) {
    if (!(n = letra(s, &c)) || c == '\r' || c == 0x7f || (c < 32 && c != '\n' && c != '\t') || (c >= 0x80 && c < 0xa0)) continue;
    char d[5] = "";
    if (c == '\t' || (c == '\n' && !campo[i].linhas)) strcpy(d, " "); else memcpy(d, s, (size_t)n);
    int k = (int)strlen(d), vale = c > 0xffff ? 2 : 1;
    if (cabe < vale || t->n + k >= (int)sizeof t->t) return;
    memmove(t->t + t->cursor + k, t->t + t->cursor, (size_t)(t->n - t->cursor) + 1);
    memcpy(t->t + t->cursor, d, (size_t)k);
    t->n += k; t->cursor += k; cabe -= vale;
  }
}

static int volta_uma(const Texto* t, int p) { if (p > 0) do p--; while (p > 0 && ((unsigned char)t->t[p] & 0xc0) == 0x80); return p; }
static int vai_uma(const Texto* t, int p) { if (p < t->n) do p++; while (p < t->n && ((unsigned char)t->t[p] & 0xc0) == 0x80); return p; }
static void tira(Texto* t, int de, int ate) {
  memmove(t->t + de, t->t + ate, (size_t)(t->n - ate) + 1);
  t->n -= ate - de; t->cursor = de;
}

/* ---- montagem: os mesmos lugares servem ao desenho e ao mouse ---- */

#define LETRA 19
#define ALTO_LINHA 23
#define MAX_LINHAS 2002
typedef struct { float x, y, l, a; } Ret;
typedef struct { int de, ate; } Fileira;
static struct { Ret janela, parada[PARADAS], teclas; float rodape, aviso; } m;

static bool existe(int p) { return p != 1 + REPETIR || tipo == 0; }
static bool dentro(Ret r, float x, float y) { return x >= r.x && x < r.x + r.l && y >= r.y && y < r.y + r.a; }

static void monta(void) {
  float l = tela_l - 40 < 960 ? tela_l - 40 : 960, x = (tela_l - l) / 2, cx = x + 236, cl = l - 236 - 34, y = 112;
  m.janela = (Ret){ x, 24, l, 672 };
  bool bug = tipo == 0;
  const float alto[1 + CAMPOS] = { 34, 34, (bug ? 7 : 13) * ALTO_LINHA + 12, 5 * ALTO_LINHA + 12, 34 };
  for (int i = 0; i <= CAMPOS; i++) {
    m.parada[i] = (Ret){ cx, y, cl, existe(i) ? alto[i] : 0 };
    if (existe(i)) y += alto[i] + 9;
  }
  m.rodape = y;
  static const float larg[3] = { 150, 240, 150 };
  float bx = x + l / 2 - (150 + 240 + 150 + 36) / 2.0f;
  for (int i = 0; i < 3; i++) { m.parada[C_ENVIAR + i] = (Ret){ bx, 612, larg[i], 40 }; bx += larg[i] + 18; }
  m.aviso = 582;
  /* o teclado da tela fica do lado que nao cobre o campo */
  bool embaixo = foco <= 1 + DESCRICAO;
  m.teclas = (Ret){ tela_l / 2 - 330, embaixo ? 412 : 30, 660, 292 };
}

static float larg_letra(const char* s, int n) { char d[5] = ""; memcpy(d, s, (size_t)n); return texto_largura(CORPO, LETRA, d); }

/* quebra por palavras; devolve quantas linhas */
static int quebra(const Texto* t, float larg, Fileira* v) {
  int n = 0, de = 0, espaco = -1, p = 0;
  float l = 0;
  while (p < t->n) {
    if (t->t[p] == '\n') { if (n < MAX_LINHAS - 1) v[n++] = (Fileira){ de, p }; de = ++p; l = 0; espaco = -1; continue; }
    int k = vai_uma(t, p) - p;
    float w = larg_letra(t->t + p, k);
    if (l + w > larg && p > de && t->t[p] != ' ') {
      int ate = espaco >= 0 ? espaco + 1 : p;
      if (n < MAX_LINHAS - 1) v[n++] = (Fileira){ de, ate };
      de = ate; espaco = -1; l = 0;
      for (int q = de; q < p; ) { int kk = vai_uma(t, q) - q; l += larg_letra(t->t + q, kk); q += kk; }
    }
    if (t->t[p] == ' ') espaco = p;
    l += w; p += k;
  }
  v[n++] = (Fileira){ de, t->n };
  return n;
}

static Fileira linhas[MAX_LINHAS];
static int linha_do(const Texto* t, int n) { int i = n - 1; while (i > 0 && t->cursor < linhas[i].de) i--; return i; }
static float x_do(const Texto* t, int de, int ate) { float l = 0; for (int p = de; p < ate; ) { int k = vai_uma(t, p) - p; l += larg_letra(t->t + p, k); p += k; } return l; }
static int perto(const Texto* t, Fileira q, float x) { /* a posicao mais perto do ponto, nesta linha */
  int p = q.de;
  float l = 0;
  while (p < q.ate) {
    int k = vai_uma(t, p) - p;
    float w = larg_letra(t->t + p, k);
    if (x < l + w / 2) break;
    l += w; p += k;
  }
  return p == q.ate && q.ate > q.de && q.ate < t->n && t->t[q.ate] != '\n' ? volta_uma(t, p) : p;
}

/* ---- comandos ---- */

static void avisa(const char* s, Cor c) { mensagem = s; cor_mensagem = c; }

static void foca(int p) { foco = p; teclado = false; pisca = SDL_GetTicks(); }
static void anda(int d) { int p = foco; do p = (p + d + PARADAS) % PARADAS; while (!existe(p)); foca(p); }
static Texto* em_uso(void) { return foco > C_TIPO && foco < C_ENVIAR ? &texto[foco - 1] : NULL; }
static void troca_tipo(int d) { tipo = (tipo + d + 4) % 4; }

static void sobe_desce(int d) { /* dentro do texto; na beira, passa para o campo vizinho */
  Texto* t = em_uso();
  if (!t || !campo[foco - 1].linhas) { anda(d); return; }
  monta();
  int n = quebra(t, m.parada[foco].l - 30, linhas), i = linha_do(t, n);
  if (i + d < 0 || i + d >= n) { anda(d); return; }
  t->cursor = perto(t, linhas[i + d], x_do(t, linhas[i].de, t->cursor));
}

/* sem os espacos das pontas; diz se sobrou algo */
static bool apara(int i, char* d) {
  const char* a = texto[i].t;
  a += strspn(a, " \n");
  size_t n = strlen(a);
  while (n && strchr(" \n", a[n - 1])) n--;
  memcpy(d, a, n);
  d[n] = 0;
  return n > 0;
}

typedef struct { char d[40000]; size_t n; } Junto;
static void poe(Junto* j, const char* nome, const char* valor) {
  static const char hexa[] = "0123456789ABCDEF";
  if (j->n + strlen(nome) + 3 * strlen(valor) + 3 > sizeof j->d) return; /* nao acontece: os limites dos campos cabem */
  j->n += (size_t)sprintf(j->d + j->n, "%s%s=", j->n && j->d[j->n - 1] != '&' && j->d[j->n - 1] != '?' ? "&" : "", nome);
  for (const unsigned char* u = (const unsigned char*)valor; *u; u++) {
    if ((*u >= 'a' && *u <= 'z') || (*u >= 'A' && *u <= 'Z') || (*u >= '0' && *u <= '9') || strchr("-_.~", *u)) j->d[j->n++] = (char)*u;
    else { j->d[j->n++] = '%'; j->d[j->n++] = hexa[*u >> 4]; j->d[j->n++] = hexa[*u & 15]; }
  }
  j->d[j->n] = 0;
}

static char limpo[CAMPOS][sizeof texto[0].t];
static void respostas(Junto* j, bool sem_longos) {
  bool bug = tipo == 0;
  char v[61 * 4];
  snprintf(v, sizeof v, "%.60s", chamado_versao());
  poe(j, F_PROJETO, PROJETO);
  poe(j, F_TIPO, tipos[tipo]);
  if (bug) { poe(j, F_VERSAO, v); poe(j, F_SISTEMA, sistema()); }
  if (bug && !sem_longos && *limpo[REPETIR]) poe(j, F_REPETIR, limpo[REPETIR]);
  if (*limpo[TITULO_]) poe(j, F_TITULO, limpo[TITULO_]);
  if (!sem_longos && *limpo[DESCRICAO]) poe(j, F_DESCRICAO, limpo[DESCRICAO]);
  if (*limpo[APELIDO]) poe(j, F_APELIDO, limpo[APELIDO]);
}

/* so nos testes, e so neste computador: MAGITEK_CHAMADO_TESTE=http://127.0.0.1:PORTA/ */
static const char* de_teste(void) {
  const char* t = getenv("MAGITEK_CHAMADO_TESTE");
  return t && !strncmp(t, "http://127.0.0.1:", 17) && !strchr(t, '@') ? t : NULL;
}

bool chamado_ensaio;
/* o endereco do formulario, ou NULL num teste sem servidor local */
static const char* base(void) { const char* t = de_teste(); return t ? t : chamado_ensaio ? NULL : FORMULARIO; }

static void envia(void) {
  static Junto j;
  static const int precisa[3] = { TITULO_, DESCRICAO, REPETIR };
  int falta = -1;
  for (int i = 0; i < CAMPOS; i++) apara(i, limpo[i]);
  for (int i = 0; i < 3 && falta < 0; i++) if (!*limpo[precisa[i]] && existe(1 + precisa[i])) falta = 1 + precisa[i];
  if (falta >= 0) { avisa("Preencha o título, a descrição e, se for bug, como repetir o erro.", 0xffecc987u); foca(falta); return; }
  char url[300];
  if (base()) snprintf(url, sizeof url, "%sformResponse", base());
  j.n = 0;
  respostas(&j, false);
  poe(&j, "fvv", "1");
  poe(&j, "pageHistory", tipo == 0 ? "0,1,2" : "0,2");
  enviando = base() && envio_comeca(url, j.d, RECEBIDO);
  if (enviando) avisa("Enviando…", CREME);
  else avisa("Não foi enviado. Confira a internet ou use Abrir no navegador. Seu texto continua aqui.", COR_RUIM);
}

static void navegador(void) {
  static Junto j;
#ifdef _WIN32
  const size_t maior = 2000; /* o Windows corta enderecos maiores */
#else
  const size_t maior = 7500;
#endif
  bool copiou = false;
  for (int i = 0; i < CAMPOS; i++) apara(i, limpo[i]);
  for (int k = 0; k < 2; k++) {
    j.n = (size_t)sprintf(j.d, "%sviewform?usp=pp_url&", base() ? base() : "");
    respostas(&j, k);
    if (j.n <= maior) break;
    static char longo[2 * sizeof limpo[0] + 100];
    snprintf(longo, sizeof longo, "%s%s%s", limpo[DESCRICAO], tipo == 0 && *limpo[REPETIR] ? "\n\nComo repetir o erro:\n" : "", tipo == 0 ? limpo[REPETIR] : "");
    if (!k) copiou = !SDL_SetClipboardText(longo);
  }
  if (de_teste() || chamado_ensaio) printf("navegador: %s\n", j.d);
  else if (SDL_OpenURL(j.d)) { avisa("Não consegui abrir o navegador. Seu texto continua aqui.", COR_RUIM); return; }
  avisa(copiou ? "O texto é longo para o endereço: ele foi copiado. Cole no formulário." : "Aberto no navegador. Seu texto continua aqui.", CREME);
}

static void fecha(void) {
  aberto = teclado = false;
  if (!havia_texto) SDL_StopTextInput();
  SDL_ShowCursor(cursor_antes);
}

static void aperta(void) {
  if (foco == C_TIPO) troca_tipo(1);
  else if (foco == C_ENVIAR) envia();
  else if (foco == C_NAVEGADOR) navegador();
  else if (foco == C_VOLTAR) fecha();
}

bool chamado_aberto(void) { return aberto; }

void chamado_abre(void) {
  if (aberto) return;
  aberto = true; antes = ~0u; segura = 0; entra = 0;
  havia_texto = SDL_IsTextInputActive();
  if (!havia_texto) SDL_StartTextInput();
  cursor_antes = SDL_ShowCursor(SDL_QUERY);
  SDL_ShowCursor(SDL_ENABLE);
  foca(C_TIPO);
  if (!enviando) mensagem = NULL;
}

/* ---- teclado da tela, para quem joga so com o controle ---- */

static const char* const tecla[5][11] = {
  { "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-" }, { "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", "ç" },
  { "a", "s", "d", "f", "g", "h", "j", "k", "l", ":", "/" }, { "z", "x", "c", "v", "b", "n", "m", ",", ".", "?", "!" },
  { "á", "à", "â", "ã", "é", "ê", "í", "ó", "ô", "õ", "ú" } };
enum { E_MAIUSCULA, E_ESPACO, E_APAGA, E_LINHA, E_PRONTO, ESPECIAIS };
static const char* const especial[ESPECIAIS] = { "Maiúscula", "Espaço", "Apagar", "Nova linha", "Pronto" };

static const char* face(int l, int c) {
  static char d[3];
  strcpy(d, tecla[l][c]);
  if (maiuscula) { if (d[0] >= 'a' && d[0] <= 'z') d[0] -= 32; else if ((unsigned char)d[0] == 0xc3) d[1] = (char)(d[1] - 32); }
  return d;
}
static Ret lugar(int l, int c) {
  const float h = 40, w = (m.teclas.l - 36) / 11, y = m.teclas.y + 36 + l * h;
  if (l < 5) return (Ret){ m.teclas.x + 18 + c * w, y, w, h };
  const float g = (m.teclas.l - 36) / ESPECIAIS;
  return (Ret){ m.teclas.x + 18 + c * g, y, g, h };
}
static void toca_tecla(void) {
  Texto* t = em_uso();
  if (!t) return;
  if (tecla_l < 5) { insere(foco - 1, face(tecla_l, tecla_c)); maiuscula = false; return; }
  switch (tecla_c) {
    case E_MAIUSCULA: maiuscula = !maiuscula; break;
    case E_ESPACO: insere(foco - 1, " "); break;
    case E_APAGA: tira(t, volta_uma(t, t->cursor), t->cursor); break;
    case E_LINHA: if (campo[foco - 1].linhas) insere(foco - 1, "\n"); break;
    case E_PRONTO: teclado = false; break;
  }
}

/* ---- entrada ---- */

static void tecla_do_pc(const SDL_KeyboardEvent* e) {
  SDL_Keycode k = e->keysym.sym;
  bool ctrl = e->keysym.mod & KMOD_CTRL, repete = e->repeat;
  Texto* t = em_uso();
  pisca = SDL_GetTicks();
  if (k == SDLK_ESCAPE) { if (repete) return; if (teclado) teclado = false; else fecha(); return; }
  if (k == SDLK_TAB) { anda(e->keysym.mod & KMOD_SHIFT ? -1 : 1); return; }
  if (k == SDLK_UP || k == SDLK_DOWN) { sobe_desce(k == SDLK_UP ? -1 : 1); return; }
  bool enter = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  if (!t) {
    int d = k == SDLK_LEFT ? -1 : k == SDLK_RIGHT ? 1 : 0;
    if (d && foco == C_TIPO) troca_tipo(d);
    else if (d && foco + d >= C_ENVIAR && foco + d < PARADAS) foca(foco + d);
    else if ((enter || k == SDLK_SPACE) && !repete) aperta();
    return;
  }
  if (enter) { if (campo[foco - 1].linhas) insere(foco - 1, "\n"); else if (!repete) anda(1); }
  else if (k == SDLK_LEFT) t->cursor = volta_uma(t, t->cursor);
  else if (k == SDLK_RIGHT) t->cursor = vai_uma(t, t->cursor);
  else if (k == SDLK_BACKSPACE) tira(t, volta_uma(t, t->cursor), t->cursor);
  else if (k == SDLK_DELETE) tira(t, t->cursor, vai_uma(t, t->cursor));
  else if (k == SDLK_HOME || k == SDLK_END) {
    monta();
    int n = quebra(t, campo[foco - 1].linhas ? m.parada[foco].l - 30 : 1e9f, linhas), i = linha_do(t, n);
    t->cursor = k == SDLK_HOME ? linhas[i].de : perto(t, linhas[i], 1e9f);
  } else if (k == SDLK_v && ctrl) {
    char* s = SDL_GetClipboardText();
    if (s) insere(foco - 1, s);
    SDL_free(s);
  }
}

static float puxa(const Texto* t, float larg) { float c = x_do(t, 0, t->cursor); return c > larg ? c - larg : 0; } /* campo de uma linha maior que a caixa */

static void clica(float x, float y) {
  monta();
  if (teclado && dentro(m.teclas, x, y)) {
    for (int l = 0; l < 6; l++) for (int c = 0; c < (l < 5 ? 11 : ESPECIAIS); c++) if (dentro(lugar(l, c), x, y)) { tecla_l = l; tecla_c = c; toca_tecla(); return; }
    return;
  }
  for (int p = 0; p < PARADAS; p++) {
    Ret r = m.parada[p];
    if (!existe(p) || !dentro(r, x, y)) continue;
    bool era = foco == p;
    if (!era || !teclado) foca(p);
    Texto* t = em_uso();
    if (!t) { if (p == C_TIPO && x < r.x + 50) troca_tipo(-1); else aperta(); return; }
    if (campo[p - 1].linhas) {
      int n = quebra(t, r.l - 30, linhas), i = t->topo + (int)((y - r.y - 6) / ALTO_LINHA);
      t->cursor = perto(t, linhas[i < 0 ? 0 : i >= n ? n - 1 : i], x - r.x - 12);
    } else t->cursor = perto(t, (Fileira){ 0, t->n }, x - r.x - 12 + puxa(t, r.l - 30));
    return;
  }
}

void chamado_evento(const SDL_Event* e, float x, float y) {
  if (!aberto || enviando) return; /* enquanto envia, nada muda: o que saiu e o que esta na tela */
  switch (e->type) {
    case SDL_KEYDOWN: tecla_do_pc(&e->key); break;
    case SDL_TEXTINPUT: if (em_uso()) { insere(foco - 1, e->text.text); pisca = SDL_GetTicks(); } break;
    case SDL_MOUSEBUTTONDOWN: if (e->button.button == SDL_BUTTON_LEFT) clica(x, y); break;
    case SDL_MOUSEWHEEL: if (em_uso() && campo[foco - 1].linhas && e->wheel.y) {
      int f = foco;
      for (int i = 0; i < 3 && foco == f; i++) { int c = em_uso()->cursor; sobe_desce(e->wheel.y > 0 ? -1 : 1); if (foco != f) { foca(f); em_uso()->cursor = c; break; } }
    } break;
    default: break;
  }
}

static void no_teclado(uint32_t novo, uint32_t b, bool pulsa) {
  int n = tecla_l < 5 ? 11 : ESPECIAIS, dl = !pulsa ? 0 : b & B_BAIXO ? 1 : b & B_CIMA ? -1 : 0, dc = !pulsa || dl ? 0 : b & B_DIR ? 1 : b & B_ESQ ? -1 : 0;
  Texto* t = em_uso();
  if (dl) {
    int l = (tecla_l + dl + 6) % 6;
    if ((l == 5) != (tecla_l == 5)) tecla_c = l == 5 ? tecla_c * ESPECIAIS / 11 : tecla_c * 11 / ESPECIAIS + 1;
    tecla_l = l;
  }
  if (dc) tecla_c = (tecla_c + dc + n) % n;
  if (novo & B_B || novo & B_START || !t) { teclado = false; return; }
  if (novo & B_A) toca_tecla();
  if (novo & B_Y) tira(t, volta_uma(t, t->cursor), t->cursor);
  if (novo & B_X) insere(foco - 1, " ");
  if (novo & B_SELECT) maiuscula = !maiuscula;
  if (novo & B_L) t->cursor = volta_uma(t, t->cursor);
  if (novo & B_R) t->cursor = vai_uma(t, t->cursor);
  if (novo) pisca = SDL_GetTicks();
}

void chamado_quadro(uint32_t b) {
  uint32_t novo = b & ~antes, dir = b & (B_CIMA | B_BAIXO | B_ESQ | B_DIR);
  antes = b;
  entra += (1 - entra) * 0.25f;
  segura = dir ? segura + 1 : 0;
  if (enviando) {
    Envio e = envio_estado();
    if (e == ENVIO_INDO) return;
    enviando = false;
    if (e == ENVIO_CHEGOU) {
      memset(texto, 0, sizeof texto);
      tipo = 0;
      foca(C_VOLTAR);
      avisa("Obrigado por ajudar! Seu chamado já está na lista do canal.", COR_PV);
    } else if (e == ENVIO_DUVIDA) avisa("O formulário demorou a responder e não dá para saber se o chamado chegou. Seu texto continua aqui.", 0xffecc987u);
    else avisa("Não foi enviado. Confira a internet ou use Abrir no navegador. Seu texto continua aqui.", COR_RUIM);
    return;
  }
  bool pulsa = (novo & dir) || (segura > 22 && segura % 5 == 0);
  if (teclado) { no_teclado(novo, b, pulsa); return; }
  if (pulsa) {
    int d = b & B_BAIXO ? 1 : b & B_CIMA ? -1 : 0, lado = b & B_DIR ? 1 : b & B_ESQ ? -1 : 0;
    if (d) anda(d);
    else if (lado && foco == C_TIPO) troca_tipo(lado);
    else if (lado && foco >= C_ENVIAR && foco + lado >= C_ENVIAR && foco + lado < PARADAS) foca(foco + lado);
  }
  if (novo & B_B) fecha();
  else if (novo & B_A) {
    if (em_uso()) { teclado = true; tecla_l = 1; tecla_c = 0; maiuscula = !em_uso()->n; em_uso()->cursor = em_uso()->n; } else aperta();
  }
}

/* ---- desenho ---- */

static void borda(Ret r, float g, Cor c) { caixa(r.x, r.y, r.l, g, c); caixa(r.x, r.y + r.a - g, r.l, g, c); caixa(r.x, r.y, g, r.a, c); caixa(r.x + r.l - g, r.y, g, r.a, c); }
static void trecho(const Texto* t, int de, int ate, float x, float y, Cor c) {
  char d[sizeof t->t];
  while (ate > de && strchr(" \n", t->t[ate - 1])) ate--;
  memcpy(d, t->t + de, (size_t)(ate - de));
  d[ate - de] = 0;
  escreve(CORPO, LETRA, x, y, ESQUERDA, c, d);
}

static void desenha_texto(int i, float op) {
  Ret r = m.parada[1 + i];
  Texto* t = &texto[i];
  bool aqui = foco == 1 + i, traco = aqui && !enviando && (SDL_GetTicks() - pisca) % 1000 < 550;
  Cor c = alfa(CREME, op);
  if (!campo[i].linhas) {
    float larg = r.l - 30, fora = aqui ? puxa(t, larg) : 0;
    int de = perto(t, (Fileira){ 0, t->n }, fora), ate = perto(t, (Fileira){ 0, t->n }, x_do(t, 0, de) + larg);
    trecho(t, de, ate, r.x + 12, r.y + 5, c);
    if (traco) caixa(r.x + 11 + x_do(t, de, t->cursor), r.y + 6, 2, r.a - 12, alfa(0xffecc987u, op));
    return;
  }
  int n = quebra(t, r.l - 30, linhas), cabem = (int)((r.a - 10) / ALTO_LINHA), onde = linha_do(t, n);
  if (onde < t->topo) t->topo = onde;
  if (onde >= t->topo + cabem) t->topo = onde - cabem + 1;
  if (t->topo > n - cabem) t->topo = n > cabem ? n - cabem : 0;
  for (int k = t->topo; k < n && k < t->topo + cabem; k++) trecho(t, linhas[k].de, linhas[k].ate, r.x + 12, r.y + 5 + (k - t->topo) * ALTO_LINHA, c);
  if (traco) caixa(r.x + 11 + x_do(t, linhas[onde].de, t->cursor), r.y + 7 + (onde - t->topo) * ALTO_LINHA, 2, ALTO_LINHA - 4, alfa(0xffecc987u, op));
  if (n > cabem) caixa(r.x + r.l - 6, r.y + 5 + (r.a - 10) * t->topo / n, 3, (r.a - 10) * cabem / n, alfa(LATAO, op));
}

static void desenha_teclado(void) {
  Ret q = m.teclas;
  caixa(q.x, q.y, q.l, q.a, 0xf40c0e26u);
  borda(q, 1.5f, LATAO);
  escreve(CORPO, 16, q.x + q.l / 2, q.y + 9, CENTRO, SUAVE, "A: escrever   Y: apagar   X: espaço   Select: maiúscula   L e R: andar no texto   B: pronto");
  for (int l = 0; l < 6; l++) for (int c = 0; c < (l < 5 ? 11 : ESPECIAIS); c++) {
    Ret r = lugar(l, c);
    bool aqui = l == tecla_l && c == tecla_c, apagada = l == 5 && c == E_LINHA && !campo[foco - 1].linhas;
    caixa(r.x + 2, r.y + 2, r.l - 4, r.a - 4, aqui ? 0xffc9a25eu : 0x28ffffffu);
    bool liga = l == 5 && c == E_MAIUSCULA && maiuscula;
    escreve(FORTE, l < 5 ? 21 : 18, r.x + r.l / 2, r.y + (l < 5 ? 7 : 9), CENTRO, aqui ? 0xffffffffu : apagada ? APAGADO : liga ? 0xffecc987u : CREME, l < 5 ? face(l, c) : especial[c]);
  }
}

void chamado_desenha(void) {
  if (!aberto) return;
  float op = entra;
  char t[120];
  monta();
  Ret j = m.janela;
  caixa(0, 0, tela_l, 720, alfa(0xb0060818u, op));
  painel(j.x, j.y, j.l, j.a, op);
  caixa(j.x + 4, j.y + 4, j.l - 8, j.a - 8, alfa(0xa80a0c22u, op));
  escreve(TITULO, 28, tela_l / 2, j.y + 14, CENTRO, alfa(CREME, op), "Enviar chamado");
  escreve(CORPO, 18, tela_l / 2, j.y + 54, CENTRO, alfa(SUAVE, op), EXPLICA);
  for (int p = 0; p <= CAMPOS; p++) {
    if (!existe(p)) continue;
    Ret r = m.parada[p];
    bool aqui = foco == p;
    escreve(CORPO, 19, r.x - 16, r.y + 5, DIREITA, alfa(aqui ? CREME : SUAVE, op), p ? campo[p - 1].nome : "Tipo");
    caixa(r.x, r.y, r.l, r.a, alfa(0xd0050716u, op));
    borda(r, aqui ? 2 : 1, alfa(aqui ? 0xffecc987u : COBRE, op));
    if (!p) {
      escreve(FORTE, 20, r.x + r.l / 2, r.y + 4, CENTRO, alfa(CREME, op), tipos[tipo]);
      icone("M15 6 L8 12 L15 18", r.x + 14, r.y + 9, 16, alfa(LATAO, op));
      icone("M9 6 L16 12 L9 18", r.x + r.l - 30, r.y + 9, 16, alfa(LATAO, op));
      continue;
    }
    desenha_texto(p - 1, op);
    if (campo[p - 1].linhas) {
      snprintf(t, sizeof t, "%d de %d", conta(texto[p - 1].t), campo[p - 1].limite);
      escreve(CORPO, 15, r.x - 16, r.y + 31, DIREITA, alfa(APAGADO, op), t);
    }
  }
  if (tipo == 0) {
    Ret r = m.parada[0];
    escreve(CORPO, 17, r.x - 16, m.rodape, DIREITA, alfa(SUAVE, op), "Vai junto");
    snprintf(t, sizeof t, "Versão: %.60s     Sistema: %s", chamado_versao(), sistema());
    escreve(FORTE, 17, r.x + 2, m.rodape, ESQUERDA, alfa(0xffe3c68eu, op), t);
  }
  if (mensagem) escreve(FORTE, 18, tela_l / 2, m.aviso, CENTRO, alfa(cor_mensagem, op), mensagem);
  static const char* const botao[3] = { "Enviar", "Abrir no navegador", "Voltar" };
  for (int i = 0; i < 3; i++) {
    Ret r = m.parada[C_ENVIAR + i];
    bool aqui = foco == C_ENVIAR + i;
    float forca = op * (enviando ? 0.45f : 1);
    caixa(r.x, r.y, r.l, r.a, alfa(aqui ? 0xffa87c3au : 0xc0141634u, forca));
    borda(r, aqui ? 2 : 1, alfa(aqui ? CREME : LATAO, forca));
    escreve(TITULO, 18, r.x + r.l / 2, r.y + 10, CENTRO, alfa(CREME, forca), botao[i]);
  }
  escreve(CORPO, 16, tela_l / 2, 662, CENTRO, alfa(APAGADO, op), "Tab: próximo campo      Setas: mudar o tipo      Esc ou B: voltar      No controle, A abre o teclado da tela");
  if (teclado && em_uso()) desenha_teclado();
}
