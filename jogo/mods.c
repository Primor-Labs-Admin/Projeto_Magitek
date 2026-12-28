#include "mods.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <zlib.h>
#include "sistema.h"
#include "../native/include/shared/ct_te_sha256.h"

#define FORMATO "magimod/1"
#define EXT ".magimod"
#define MAX_PACOTE (64u << 20)
#define MAX_JSON (4u << 20)
#define MAX_ARQUIVOS 2000
#define MAX_MODS 200

Mod* mods;
int mods_n;
char mods_recusado[MODS_RECUSADOS][220];
int mods_recusados;

/* ---- JSON ---- */

typedef struct No { char tipo; char* chave; char* texto; double num; struct No *filho, *irmao; } No; /* tipo: { [ " n t f z */
typedef struct { const char *p, *fim; int fundo; bool ruim; } Leitor;

static void no_solta(No* n) {
  while (n) { No* i = n->irmao; no_solta(n->filho); free(n->chave); free(n->texto); free(n); n = i; }
}

static void pula(Leitor* l) { while (l->p < l->fim && strchr(" \t\r\n", *l->p) && *l->p) l->p++; }

static int hexa(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }

static long quatro(Leitor* l) {
  long v = 0;
  if (l->fim - l->p < 4) return -1;
  for (int i = 0; i < 4; i++) { int h = hexa(*l->p++); if (h < 0) return -1; v = v * 16 + h; }
  return v;
}

static char* le_texto(Leitor* l) {
  if (l->p >= l->fim || *l->p != '"') { l->ruim = true; return NULL; }
  l->p++;
  const char* a = l->p;
  while (a < l->fim && *a != '"') a += *a == '\\' ? 2 : 1;
  if (a >= l->fim) { l->ruim = true; return NULL; }
  char *s = malloc((size_t)(a - l->p) + 1), *d = s; /* nenhum escape cresce ao virar UTF-8 */
  if (!s) { l->ruim = true; return NULL; }
  while (l->p < l->fim && *l->p != '"') {
    char c = *l->p++;
    if ((unsigned char)c < 32) break;
    if (c != '\\') { *d++ = c; continue; }
    c = *l->p++;
    const char *de = "\"\\/bfnrt", *para = "\"\\/\b\f\n\r\t", *q = c ? strchr(de, c) : NULL;
    if (q) { *d++ = para[q - de]; continue; }
    long v = c == 'u' ? quatro(l) : -1;
    if (v >= 0xd800 && v < 0xdc00 && l->fim - l->p > 6 && l->p[0] == '\\' && l->p[1] == 'u') {
      l->p += 2;
      long b = quatro(l);
      v = b >= 0xdc00 && b < 0xe000 ? 0x10000 + ((v - 0xd800) << 10) + (b - 0xdc00) : -1;
    }
    if (v <= 0 || (v >= 0xd800 && v < 0xe000)) { free(s); l->ruim = true; return NULL; }
    if (v < 0x80) *d++ = (char)v;
    else if (v < 0x800) { *d++ = (char)(0xc0 | v >> 6); *d++ = (char)(0x80 | (v & 63)); }
    else if (v < 0x10000) { *d++ = (char)(0xe0 | v >> 12); *d++ = (char)(0x80 | (v >> 6 & 63)); *d++ = (char)(0x80 | (v & 63)); }
    else { *d++ = (char)(0xf0 | v >> 18); *d++ = (char)(0x80 | (v >> 12 & 63)); *d++ = (char)(0x80 | (v >> 6 & 63)); *d++ = (char)(0x80 | (v & 63)); }
  }
  if (l->p >= l->fim || *l->p != '"') { free(s); l->ruim = true; return NULL; }
  l->p++;
  *d = 0;
  return s;
}

static No* le_valor(Leitor* l) {
  pula(l);
  No* n = calloc(1, sizeof *n);
  if (!n || l->p >= l->fim || l->fundo > 24) { free(n); l->ruim = true; return NULL; }
  char c = *l->p;
  if (c == '{' || c == '[') {
    char fecha = c == '{' ? '}' : ']';
    n->tipo = c;
    l->p++; l->fundo++;
    No** onde = &n->filho;
    pula(l);
    if (l->p < l->fim && *l->p == fecha) { l->p++; l->fundo--; return n; }
    while (!l->ruim) {
      char* k = NULL;
      if (c == '{') {
        pula(l);
        k = le_texto(l);
        pula(l);
        if (l->p >= l->fim || *l->p++ != ':') l->ruim = true;
      }
      No* f = l->ruim ? NULL : le_valor(l);
      if (!f) { free(k); break; }
      f->chave = k; *onde = f; onde = &f->irmao;
      pula(l);
      if (l->p >= l->fim) l->ruim = true;
      else if (*l->p == ',') l->p++;
      else if (*l->p == fecha) { l->p++; break; }
      else l->ruim = true;
    }
    l->fundo--;
  } else if (c == '"') { n->tipo = c; n->texto = le_texto(l); }
  else if (l->fim - l->p >= 4 && !memcmp(l->p, "true", 4)) { n->tipo = 't'; l->p += 4; }
  else if (l->fim - l->p >= 4 && !memcmp(l->p, "null", 4)) { n->tipo = 'z'; l->p += 4; }
  else if (l->fim - l->p >= 5 && !memcmp(l->p, "false", 5)) { n->tipo = 'f'; l->p += 5; }
  else if (c == '-' || (c >= '0' && c <= '9')) { /* o buffer termina em zero */
    char* f;
    n->tipo = 'n'; n->num = strtod(l->p, &f); l->p = f;
  } else l->ruim = true;
  if (l->ruim) { no_solta(n); return NULL; }
  return n;
}

static No* json_le(const char* s, size_t n) { /* s[n] tem de ser 0 */
  Leitor l = { s, s + n, 0, false };
  if (n >= 3 && !memcmp(s, "\xef\xbb\xbf", 3)) l.p += 3;
  No* r = le_valor(&l);
  pula(&l);
  if (r && l.p != l.fim) { no_solta(r); r = NULL; }
  return r;
}

static No* campo(const No* n, const char* k, char tipo) {
  if (n && n->tipo == '{') for (No* f = n->filho; f; f = f->irmao) if (!strcmp(f->chave, k)) return !tipo || f->tipo == tipo ? f : NULL;
  return NULL;
}
static const char* texto(const No* n, const char* k) { No* f = campo(n, k, '"'); return f ? f->texto : NULL; }

/* ---- arquivos ---- */

static char* le_tudo(const char* c, size_t max, size_t* n) {
  struct stat s;
  if (stat(c, &s) || !S_ISREG(s.st_mode) || (size_t)s.st_size > max) return NULL;
  FILE* f = fopen(c, "rb");
  if (!f) return NULL;
  char* d = malloc((size_t)s.st_size + 1);
  *n = d ? fread(d, 1, (size_t)s.st_size, f) : 0;
  fclose(f);
  if (d) d[*n] = 0;
  return d;
}

static unsigned l16(const uint8_t* p) { return p[0] | (unsigned)p[1] << 8; }
static uint32_t l32(const uint8_t* p) { return l16(p) | (uint32_t)l16(p + 2) << 16; }

typedef struct { char nome[256]; uint32_t onde, junto, solto, crc; int metodo; } Entrada;

static bool nome_seguro(const char* s) {
  if (!*s || *s == '/' || strpbrk(s, "\\:")) return false;
  for (const char* p = s; p; p = strchr(p, '/')) {
    if (*p == '/') p++;
    size_t n = strcspn(p, "/");
    if (!n || (n == 1 && *p == '.') || (n == 2 && !memcmp(p, "..", 2))) return false;
  }
  return true;
}

static bool extensao_aceita(const char* s) { /* so o que o motor usa ou o que explica o mod */
  const char *b = strrchr(s, '/'), *x = strrchr(b ? b : s, '.');
  return x && (!strcasecmp(x, ".json") || !strcasecmp(x, ".txt") || !strcasecmp(x, ".md"));
}

/* Le o indice do ZIP e confere cada nome. Devolve NULL e o motivo em `erro`. */
static Entrada* zip_indice(const uint8_t* z, size_t n, int* quantas, char* erro, size_t te) {
  *quantas = 0;
  size_t f = n < 22 ? 0 : n - 22, limite = n > 65557 ? n - 65557 : 0;
  while (n >= 22 && f > limite && l32(z + f) != 0x06054b50) f--;
  if (n < 22 || l32(z + f) != 0x06054b50) { snprintf(erro, te, "não é um ZIP legível"); return NULL; }
  unsigned total = l16(z + f + 10);
  size_t p = l32(z + f + 16);
  if (!total || total > MAX_ARQUIVOS) { snprintf(erro, te, "vazio ou com arquivos demais"); return NULL; }
  Entrada* e = calloc(total, sizeof *e);
  uint64_t soma = 0;
  const char* ruim = e ? NULL : "sem memória";
  for (unsigned i = 0; !ruim && i < total; i++) {
    if (p > n || n - p < 46 || l32(z + p) != 0x02014b50) { ruim = "índice estragado"; break; }
    unsigned nn = l16(z + p + 28), modo = l32(z + p + 38) >> 28;
    size_t salto = 46 + (size_t)nn + l16(z + p + 30) + l16(z + p + 32);
    if (n - p < salto || !nn || nn >= sizeof e->nome) { ruim = "índice estragado"; break; }
    Entrada* k = &e[*quantas];
    memcpy(k->nome, z + p + 46, nn);
    k->nome[nn] = 0;
    bool pasta = k->nome[nn - 1] == '/';
    if (pasta) k->nome[nn - 1] = 0;
    k->metodo = (int)l16(z + p + 10); k->crc = l32(z + p + 16);
    k->junto = l32(z + p + 20); k->solto = l32(z + p + 24); k->onde = l32(z + p + 42);
    if (strlen(k->nome) != nn - pasta || !nome_seguro(k->nome)) ruim = "caminho perigoso dentro do pacote";
    else if ((modo && modo != 8 && !(pasta && modo == 4)) || (z[p + 8] & 1)) ruim = "arquivo especial ou com senha";
    else if (!pasta && !extensao_aceita(k->nome)) ruim = "só pode ter .json, .txt e .md";
    for (int j = 0; !ruim && j < *quantas; j++) if (!strcmp(e[j].nome, k->nome)) ruim = "arquivo repetido";
    if ((soma += k->solto) > MAX_PACOTE) ruim = "grande demais";
    if (pasta) memset(k, 0, sizeof *k); else ++*quantas;
    p += salto;
  }
  if (ruim) { snprintf(erro, te, "%s", ruim); free(e); return NULL; }
  return e;
}

static char* zip_tira(const uint8_t* z, size_t n, const Entrada* e) {
  if (e->solto > MAX_JSON || e->onde > n || n - e->onde < 30 || l32(z + e->onde) != 0x04034b50) return NULL;
  size_t d = e->onde + 30u + l16(z + e->onde + 26) + l16(z + e->onde + 28);
  if (d > n || n - d < e->junto) return NULL;
  char* s = malloc((size_t)e->solto + 1);
  if (!s) return NULL;
  bool ok = false;
  if (e->metodo == 0 && e->junto == e->solto) { memcpy(s, z + d, e->solto); ok = true; }
  else if (e->metodo == 8) {
    z_stream i = { .next_in = (Bytef*)(uintptr_t)(z + d), .avail_in = e->junto, .next_out = (Bytef*)s, .avail_out = e->solto };
    if (inflateInit2(&i, -MAX_WBITS) == Z_OK) {
      ok = inflate(&i, Z_FINISH) == Z_STREAM_END && i.total_out == e->solto;
      inflateEnd(&i);
    }
  }
  if (!ok || crc32(0, (const Bytef*)s, e->solto) != e->crc) { free(s); return NULL; }
  s[e->solto] = 0;
  return s;
}

/* ---- mod.json ---- */

static bool id_bom(const char* s) {
  size_t n = s ? strlen(s) : 0;
  return n && n < MODS_ID && strspn(s, "abcdefghijklmnopqrstuvwxyz0123456789_") == n;
}

/* "C2:5DE2" -> posicao no arquivo da ROM (bancos C0 a FF) */
static long endereco(const char* s) {
  int h[6], k = 0;
  if (!s || strlen(s) != 7 || s[2] != ':') return -1;
  for (int i = 0; i < 7; i++) if (i != 2 && (h[k++] = hexa(s[i])) < 0) return -1;
  int banco = h[0] * 16 + h[1];
  return banco < 0xc0 ? -1 : (long)(banco & 0x3f) << 16 | h[2] << 12 | h[3] << 8 | h[4] << 4 | h[5];
}

static int le_hexa(const char* s, uint8_t* d, int max) { /* -1 se nao for hexadecimal */
  int n = 0;
  while (*s) {
    if (strchr(" ,\n\t\r", *s)) { s++; continue; }
    int a = hexa(s[0]), b = a < 0 ? -1 : hexa(s[1]);
    if (b < 0 || n >= max) return -1;
    d[n++] = (uint8_t)(a * 16 + b);
    s += 2;
  }
  return n;
}

static void mod_solta(Mod* m) {
  for (int i = 0; m->opcao && i < m->opcoes; i++) {
    for (int k = 0; k < m->opcao[i].trocas; k++) free(m->opcao[i].troca[k].novos);
    free(m->opcao[i].troca);
    free(m->opcao[i].letras);
  }
  free(m->opcao);
  memset(m, 0, sizeof *m);
}

static const uint8_t* trocado(const Troca* t, const uint8_t* rom) { return t->novos ? t->novos : rom + t->de; }

static bool sha_bate(const Troca* t, const uint8_t* rom) {
  uint8_t *v = malloc((size_t)t->n), h[32];
  if (!v) return false;
  for (int i = 0; i < t->n; i++) v[i] = rom[t->onde + (size_t)i * (size_t)t->passo];
  CtTeSha256(v, (size_t)t->n, h);
  free(v);
  return !memcmp(h, t->sha, 32);
}

static const char* le_troca(const No* n, Troca* t, const uint8_t* rom, size_t tam) {
  const char *novos = texto(n, "bytes"), *copia = texto(n, "copiar"), *sha = texto(n, "orig_sha256");
  const No *passo = campo(n, "passo", 0), *quanto = campo(n, "tamanho", 'n');
  long o = endereco(texto(n, "addr"));
  if (o < 0) return "endereço inválido";
  if (!novos == !copia) return "a troca precisa de bytes ou de copiar, um dos dois";
  if (passo && (passo->tipo != 'n' || passo->num < 1 || passo->num > 4096)) return "passo inválido";
  t->onde = (uint32_t)o;
  t->passo = passo ? (int)passo->num : 1;
  if (novos) {
    size_t max = strlen(novos) / 2;
    t->novos = malloc(max + 1);
    if (!t->novos || (t->n = le_hexa(novos, t->novos, (int)max)) < 1) { t->n = 0; return "bytes inválidos"; }
  } else {
    long d = endereco(copia);
    if (d < 0 || !quanto || quanto->num < 1 || quanto->num > 65536 || (size_t)d + (size_t)quanto->num > tam) return "copiar inválido";
    t->de = (uint32_t)d; t->n = (int)quanto->num;
  }
  if ((size_t)o + (size_t)(t->n - 1) * (size_t)t->passo >= tam) return "troca fora da ROM";
  if (!sha || strlen(sha) != 64 || le_hexa(sha, t->sha, 32) != 32) return "falta orig_sha256";
  if (!sha_bate(t, rom)) return "feito para outra ROM (os bytes originais não conferem)";
  if (novos) {
    bool igual = true;
    for (int i = 0; i < t->n && igual; i++) igual = t->novos[i] == rom[t->onde + (size_t)i * (size_t)t->passo];
    if (igual) return "a troca só repete bytes da ROM";
  }
  return NULL;
}

static const char* le_relacao(const No* n, const char* k, char d[][MODS_ID], int* quantos, const char* eu) {
  const No* l = campo(n, k, 0);
  if (!l) return NULL;
  if (l->tipo != '[') return "requer e conflita são listas de ids";
  for (const No* f = l->filho; f; f = f->irmao) {
    if (f->tipo != '"' || !id_bom(f->texto) || !strcmp(f->texto, eu) || *quantos >= MODS_RELACOES) return "id inválido em requer ou conflita";
    snprintf(d[(*quantos)++], MODS_ID, "%s", f->texto);
  }
  return NULL;
}

static bool tem(char l[][MODS_ID], int n, const char* id) {
  for (int i = 0; i < n; i++) if (!strcmp(l[i], id)) return true;
  return false;
}

/* {"C8": "ç"}: codigo em hexadecimal e a letra em UTF-8, uma so */
static const char* le_letras(const No* l, char t[256][5]) {
  if (!l) return NULL;
  if (l->tipo != '{') return "letras: use {\"código\": \"letra\"}";
  for (const No* f = l->filho; f; f = f->irmao) {
    uint8_t c;
    size_t n = f->texto ? strlen(f->texto) : 0;
    const uint8_t* s = (const uint8_t*)f->texto;
    if (f->tipo != '"' || strlen(f->chave) != 2 || le_hexa(f->chave, &c, 1) != 1) return "letras: código inválido";
    if (!n || n > 4 || n != (s[0] < 0x80 ? 1u : s[0] < 0xe0 ? 2u : s[0] < 0xf0 ? 3u : 4u) || s[0] < 0x21) return "letras: uma letra por código";
    memcpy(t[c], f->texto, n + 1);
  }
  return NULL;
}

/* Preenche m a partir do mod.json. Devolve NULL se esta tudo certo. */
static const char* le_mod(const char* s, size_t n, const char* pasta, Mod* m, const uint8_t* rom, size_t tam) {
  No* j = json_le(s, n);
  const char *ruim = NULL, *id = texto(j, "id"), *nome = texto(j, "name"), *desc = texto(j, "description");
  const No* ops = campo(j, "options", '[');
  memset(m, 0, sizeof *m);
  if (!j || j->tipo != '{') ruim = "mod.json não é um JSON válido";
  else if (!id_bom(id) || strcmp(id, pasta)) ruim = "o id tem de ser igual ao nome da pasta e só ter a-z, 0-9 e _";
  else if (!nome || !*nome) ruim = "falta name";
  else if (!ops || !ops->filho || !ops->filho->irmao) ruim = "options precisa de duas opções ou mais";
  if (!ruim) {
    snprintf(m->id, sizeof m->id, "%s", id);
    snprintf(m->nome, sizeof m->nome, "%s", nome);
    snprintf(m->desc, sizeof m->desc, "%s", desc ? desc : "");
    ruim = le_relacao(j, "requer", m->requer, &m->requeridos, id);
    if (!ruim) ruim = le_relacao(j, "conflita", m->conflita, &m->conflitos, id);
    for (int i = 0; !ruim && i < m->requeridos; i++) if (tem(m->conflita, m->conflitos, m->requer[i])) ruim = "o mesmo id em requer e em conflita";
  }
  if (!ruim) {
    int q = 0;
    for (const No* o = ops->filho; o; o = o->irmao) q++;
    m->opcao = calloc((size_t)q, sizeof *m->opcao);
    if (!m->opcao) ruim = "sem memória";
    for (const No* o = ops->filho; !ruim && o; o = o->irmao) {
      Opcao* p = &m->opcao[m->opcoes++];
      const char *oi = texto(o, "id"), *on = texto(o, "name"), *vidro = texto(campo(o, "interface", '{'), "vidro");
      const No* t = campo(o, "patches", '[');
      if (!id_bom(oi) || !on || !*on || !t) { ruim = "cada opção precisa de id, name e patches"; break; }
      for (int i = 0; i < m->opcoes - 1; i++) if (!strcmp(m->opcao[i].id, oi)) ruim = "opção repetida";
      snprintf(p->id, sizeof p->id, "%s", oi);
      snprintf(p->nome, sizeof p->nome, "%s", on);
      if (campo(o, "interface", 0)) {
        const No* i = campo(o, "interface", '{');
        const No *menu = campo(i, "letras", 0), *fala = campo(i, "letras_falas", 0);
        uint8_t c[3];
        if (menu || fala) {
          if (!(p->letras = calloc(2, sizeof *p->letras))) { ruim = "sem memória"; break; }
          if ((ruim = le_letras(menu, p->letras[0])) || (ruim = le_letras(fala, p->letras[1]))) break;
        }
        bool cor = campo(i, "vidro", 0);
        if (cor ? !vidro || strlen(vidro) != 7 || *vidro != '#' || le_hexa(vidro + 1, c, 3) != 3 : !p->letras) { ruim = "interface: vidro no formato #rrggbb, letras ou letras_falas"; break; }
        if (cor) p->vidro = 0xff000000u | (uint32_t)c[0] << 16 | (uint32_t)c[1] << 8 | c[2];
      }
      if (m->opcoes == 1 && (t->filho || p->vidro || p->letras)) { ruim = "a primeira opção é a desligada e não muda nada"; break; }
      int k = 0;
      for (const No* f = t->filho; f; f = f->irmao) k++;
      if (k && !(p->troca = calloc((size_t)k, sizeof *p->troca))) ruim = "sem memória";
      for (const No* f = t->filho; !ruim && f; f = f->irmao) ruim = le_troca(f, &p->troca[p->trocas++], rom, tam);
    }
  }
  no_solta(j);
  if (ruim) mod_solta(m);
  return ruim;
}

/* ---- lista ---- */

static void recusa(const char* quem, const char* por) {
  if (mods_recusados < MODS_RECUSADOS) snprintf(mods_recusado[mods_recusados++], sizeof mods_recusado[0], "%s: %s", quem, por);
}

int mods_acha(const char* id) {
  for (int i = 0; i < mods_n; i++) if (!strcmp(mods[i].id, id)) return i;
  return -1;
}

static void guarda(Mod* m, const char* origem) {
  if (mods_acha(m->id) >= 0 || mods_n >= MAX_MODS) { recusa(origem, mods_n >= MAX_MODS ? "mods demais" : "já há um mod com este id"); mod_solta(m); return; }
  snprintf(m->origem, sizeof m->origem, "%s", origem);
  mods[mods_n++] = *m;
}

/* Confere o pacote inteiro. Os mods vao para d (ate MAX_MODS); devolve quantos, ou -1 e o motivo. */
static int le_pacote(const char* c, Mod* d, char* nome, size_t tn, char* erro, size_t te, const uint8_t* rom, size_t tam) {
  size_t n;
  uint8_t* z = (uint8_t*)le_tudo(c, MAX_PACOTE, &n);
  int q, feitos = 0, listados = 0;
  if (!z) { snprintf(erro, te, "não abre ou passa de 64 MiB"); return -1; }
  Entrada* e = zip_indice(z, n, &q, erro, te);
  if (!e) { free(z); return -1; }
  No* j = NULL;
  const char* ruim = NULL;
  for (int i = 0; i < q; i++) if (!strcmp(e[i].nome, "pacote.json")) {
    char* s = zip_tira(z, n, &e[i]);
    if (s) j = json_le(s, e[i].solto);
    free(s);
  }
  const char *f = texto(j, "formato"), *titulo = texto(j, "nome");
  const No* lista = campo(j, "mods", '[');
  if (f && !strncmp(f, "trsmod/", 7)) ruim = "é um mod do The Rainbow Shell (Chrono Trigger)";
  else if (!f || strcmp(f, FORMATO) || !lista || !lista->filho) ruim = "falta um pacote.json no formato " FORMATO;
  if (!ruim) snprintf(nome, tn, "%s", titulo && *titulo ? titulo : "Sem nome");
  for (const No* m = ruim ? NULL : lista->filho; m; m = m->irmao) {
    if (m->tipo != '"' || !id_bom(m->texto) || listados++ >= MAX_MODS) { ruim = "lista de mods inválida no pacote.json"; break; }
    char alvo[80];
    int k = 0;
    snprintf(alvo, sizeof alvo, "%s/mod.json", m->texto);
    while (k < q && strcmp(e[k].nome, alvo)) k++;
    char* s = k < q ? zip_tira(z, n, &e[k]) : NULL;
    ruim = s ? le_mod(s, e[k].solto, m->texto, &d[feitos], rom, tam) : "um mod da lista não tem mod.json legível";
    free(s);
    if (ruim) break;
    for (int i = 0; i < feitos; i++) if (!strcmp(d[i].id, d[feitos].id)) ruim = "o mesmo mod duas vezes na lista";
    feitos++;
    if (ruim) break;
  }
  for (int i = 0; !ruim && i < q; i++) { /* nada fora das pastas listadas */
    if (!strcmp(e[i].nome, "pacote.json")) continue;
    bool dentro = false;
    for (int k = 0; k < feitos && !dentro; k++) { size_t t = strlen(d[k].id); dentro = !strncmp(e[i].nome, d[k].id, t) && e[i].nome[t] == '/'; }
    if (!dentro) ruim = "arquivo fora das pastas listadas no pacote.json";
  }
  if (ruim) {
    snprintf(erro, te, "%s", ruim);
    while (feitos) mod_solta(&d[--feitos]);
    feitos = -1;
  }
  no_solta(j); free(e); free(z);
  return feitos;
}

static int por_nome(const void* a, const void* b) { return strcmp(*(char* const*)a, *(char* const*)b); }

static void le_pasta(const char* pasta, const char* rotulo, const uint8_t* rom, size_t tam) {
  char* nomes[512];
  int n = 0;
  DIR* p = opendir(pasta);
  if (!p) return;
  for (struct dirent* e; n < 512 && (e = readdir(p));) if (e->d_name[0] != '.' && (nomes[n] = strdup(e->d_name))) n++;
  closedir(p);
  qsort(nomes, (size_t)n, sizeof *nomes, por_nome);
  Mod* d = calloc(MAX_MODS, sizeof *d);
  for (int i = 0; i < n; i++) {
    char c[1400], nome[128], erro[160];
    const char* x = strrchr(nomes[i], '.');
    struct stat s;
    snprintf(c, sizeof c, "%s/%s", pasta, nomes[i]);
    if (d && x && !strcasecmp(x, EXT)) {
      int q = le_pacote(c, d, nome, sizeof nome, erro, sizeof erro, rom, tam);
      if (q < 0) recusa(nomes[i], erro);
      for (int k = 0; k < q; k++) guarda(&d[k], nome);
    } else if (x && !strcasecmp(x, ".trsmod")) recusa(nomes[i], "é um mod do The Rainbow Shell (Chrono Trigger)");
    else if (d && !stat(c, &s) && S_ISDIR(s.st_mode)) {
      size_t t;
      snprintf(c, sizeof c, "%s/%s/mod.json", pasta, nomes[i]);
      char* j = le_tudo(c, MAX_JSON, &t);
      if (j) {
        const char* ruim = le_mod(j, t, nomes[i], d, rom, tam);
        if (ruim) recusa(nomes[i], ruim);
        else guarda(d, rotulo);
      }
      free(j);
    }
    free(nomes[i]);
  }
  free(d);
}

void mods_le(const char* const* pastas, int n, const uint8_t* rom, size_t tam) {
  char antes[16384];
  mods_escolhas(antes, sizeof antes, ',');
  for (int i = 0; i < mods_n; i++) mod_solta(&mods[i]);
  mods_n = mods_recusados = 0;
  if (!mods && !(mods = calloc(MAX_MODS, sizeof *mods))) return;
  for (int i = 0; i < n; i++) le_pasta(pastas[i], i < n - 1 ? "Vem com o programa" : "Da sua pasta de mods", rom, tam);
  mods_escolhe(antes);
}

/* ---- escolhas ---- */



bool mods_muda(int alvo, int o, char* diz, size_t tam) {
  int antes[MAX_MODS], fila[64], n = 0;
  size_t usado = 0;
  *diz = 0;
  if (alvo < 0 || alvo >= mods_n || o < 0 || o >= mods[alvo].opcoes) return false;
  for (int i = 0; i < mods_n; i++) antes[i] = mods[i].escolha;
  mods[alvo].escolha = o;
  fila[n++] = alvo;
#define DIZ(...) do { int k_ = snprintf(diz + usado, tam - usado, __VA_ARGS__); if (k_ > 0) usado = usado + (size_t)k_ < tam ? usado + (size_t)k_ : tam - 1; } while (0)
  for (int f = 0; f < n; f++) {
    Mod* m = &mods[fila[f]];
    if (!m->escolha) { /* desligou: quem depende dele desliga junto */
      for (int i = 0; i < mods_n; i++) if (mods[i].escolha && tem(mods[i].requer, mods[i].requeridos, m->id)) {
        mods[i].escolha = 0;
        DIZ("%s desligado: precisa de %s. ", mods[i].nome, m->nome);
        if (n < 64) fila[n++] = i;
      }
      continue;
    }
    for (int r = 0; r < m->requeridos; r++) {
      int i = mods_acha(m->requer[r]);
      if (i < 0) {
        for (int k = 0; k < mods_n; k++) mods[k].escolha = antes[k];
        snprintf(diz, tam, "%s precisa do mod “%s”, que não está instalado.", m->nome, m->requer[r]);
        return false;
      }
      if (mods[i].escolha) continue;
      mods[i].escolha = 1;
      DIZ("%s ligado junto: %s precisa dele. ", mods[i].nome, m->nome);
      if (n < 64) fila[n++] = i;
    }
    for (int i = 0; i < mods_n; i++) {
      Mod* c = &mods[i];
      if (c == m || !c->escolha || !(tem(m->conflita, m->conflitos, c->id) || tem(c->conflita, c->conflitos, m->id))) continue;
      c->escolha = 0;
      DIZ("%s desligado: conflita com %s. ", c->nome, m->nome);
      if (n < 64) fila[n++] = i;
    }
  }
#undef DIZ
  if (mods[alvo].escolha == o) return true;
  for (int k = 0; k < mods_n; k++) mods[k].escolha = antes[k];
  snprintf(diz, tam, "%s precisa de mods que conflitam entre si.", mods[alvo].nome);
  return false;
}

void mods_escolhe(const char* s) {
  char t[128], diz[400];
  while (*s) {
    size_t n = strcspn(s, ",\n\r");
    if (n && n < sizeof t) {
      memcpy(t, s, n);
      t[n] = 0;
      char* o = strchr(t, '=');
      if (o) {
        *o++ = 0;
        int i = mods_acha(t);
        /* pela regra normal, para um arquivo mexido a mao nao ligar dois mods que conflitam */
        for (int k = 0; i >= 0 && k < mods[i].opcoes; k++) if (!strcmp(mods[i].opcao[k].id, o)) mods_muda(i, k, diz, sizeof diz);
      }
    }
    s += n;
    if (*s) s++;
  }
}

void mods_escolhas(char* s, size_t tam, char separa) {
  size_t n = 0;
  *s = 0;
  for (int i = 0; i < mods_n; i++) if (mods[i].escolha) {
    size_t falta = tam - n;
    int k = snprintf(s + n, falta, "%.*s%s=%s", n > 0, &separa, mods[i].id, mods[i].opcao[mods[i].escolha].id);
    if (k < 0 || (size_t)k >= falta) { s[n] = 0; return; }
    n += (size_t)k;
  }
}

int mods_ligados(void) {
  int n = 0;
  for (int i = 0; i < mods_n; i++) n += mods[i].escolha > 0;
  return n;
}

static void junta(char* s, size_t tam, const char* rotulo, int* n, const char* id) {
  int i = mods_acha(id);
  size_t u = strlen(s);
  snprintf(s + u, tam - u, "%s%s", (*n)++ ? ", " : rotulo, i < 0 ? id : mods[i].nome);
}

void mods_relacoes(int k, char* s, size_t tam) {
  const Mod* m = &mods[k];
  int n = 0;
  *s = 0;
  for (int i = 0; i < m->requeridos; i++) junta(s, tam, "Precisa de: ", &n, m->requer[i]);
  if (n) { size_t u = strlen(s); snprintf(s + u, tam - u, ". "); }
  n = 0;
  for (int i = 0; i < m->conflitos; i++) junta(s, tam, "Conflita com: ", &n, m->conflita[i]);
  for (int i = 0; i < mods_n; i++) /* conflito declarado so do outro lado tambem conta */
    if (i != k && tem(mods[i].conflita, mods[i].conflitos, m->id) && !tem((char(*)[MODS_ID])(uintptr_t)m->conflita, m->conflitos, mods[i].id)) junta(s, tam, "Conflita com: ", &n, mods[i].id);
  if (n) { size_t u = strlen(s); snprintf(s + u, tam - u, "."); }
}

/* ---- ROM ---- */

long (*mods_recusa)(const uint8_t* limpa, const uint8_t* nova);

uint8_t* mods_aplica(const uint8_t* rom, size_t tam) {
  uint8_t *nova = malloc(tam), *dono = calloc(tam, 1); /* dono: numero do mod + 1 */
  if (!nova || !dono) { free(nova); free(dono); return NULL; }
  memcpy(nova, rom, tam);
  for (int i = 0; i < mods_n; i++) {
    Mod* m = &mods[i];
    const Opcao* o = &m->opcao[m->escolha];
    m->erro[0] = 0;
    for (int k = 0; k < o->trocas && !m->erro[0]; k++)
      for (int b = 0; b < o->troca[k].n; b++) {
        int d = dono[o->troca[k].onde + (size_t)b * (size_t)o->troca[k].passo];
        if (d && d != i + 1) { snprintf(m->erro, sizeof m->erro, "mexe no mesmo lugar do jogo que %s", mods[d - 1].nome); break; }
      }
    if (m->erro[0]) continue;
    for (int k = 0; k < o->trocas; k++) {
      const uint8_t* s = trocado(&o->troca[k], rom);
      for (int b = 0; b < o->troca[k].n; b++) {
        size_t onde = o->troca[k].onde + (size_t)b * (size_t)o->troca[k].passo;
        nova[onde] = s[b];
        dono[onde] = (uint8_t)(i + 1);
      }
    }
    if (o->trocas && mods_recusa && mods_recusa(rom, nova) >= 0) {
      snprintf(m->erro, sizeof m->erro, "troca código do processador original, que este programa não usa");
      for (size_t k = 0; k < tam; k++) if (dono[k] == i + 1) { nova[k] = rom[k]; dono[k] = 0; }
    }
  }
  free(dono);
  return nova;
}

uint32_t mods_vidro(void) {
  for (int i = 0; i < mods_n; i++) if (mods[i].opcao[mods[i].escolha].vidro) return mods[i].opcao[mods[i].escolha].vidro;
  return 0;
}

void mods_letras(char t[2][256][5]) {
  memset(t, 0, 2 * sizeof *t);
  for (int i = 0; i < mods_n; i++) {
    char (*l)[256][5] = mods[i].erro[0] ? NULL : mods[i].opcao[mods[i].escolha].letras;
    for (int k = 0; l && k < 2; k++) for (int c = 0; c < 256; c++) if (*l[k][c]) memcpy(t[k][c], l[k][c], 5);
  }
}

bool mods_instala(const char* pacote, const char* pasta, const uint8_t* rom, size_t tam, char* diz, size_t td) {
  const char *b = nome_do_arquivo(pacote), *x = strrchr(pacote, '.');
  char nome[128], erro[160], c[1400], t[1420];
  if (!x || strcasecmp(x, EXT)) { snprintf(diz, td, "Um pacote de mods termina em %s", EXT); return false; }
  Mod* d = calloc(MAX_MODS, sizeof *d);
  int q = d ? le_pacote(pacote, d, nome, sizeof nome, erro, sizeof erro, rom, tam) : -1;
  for (int i = 0; i < q; i++) mod_solta(&d[i]);
  if (!d) snprintf(erro, sizeof erro, "sem memória");
  free(d);
  if (q < 0) { snprintf(diz, td, "Pacote recusado: %s", erro); return false; }
  size_t n;
  char* s = le_tudo(pacote, MAX_PACOTE, &n);
  cria_pasta(pasta);
  snprintf(c, sizeof c, "%s/%s", pasta, b);
  snprintf(t, sizeof t, "%s.novo", c);
  FILE* f = s ? fopen(t, "wb") : NULL;
  bool ok = f && fwrite(s, 1, n, f) == n;
  if (f) ok = !fclose(f) && ok;
  ok = ok && !troca_arquivo(t, c);
  free(s);
  if (ok) snprintf(diz, td, "%s instalado: %d %s", nome, q, q == 1 ? "mod" : "mods");
  else snprintf(diz, td, "Não consegui copiar o pacote para %s", pasta);
  return ok;
}
