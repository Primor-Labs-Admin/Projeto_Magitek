#include "envio.h"
#include <SDL.h>
#include <stdlib.h>
#include <string.h>
#include "sistema.h"

#define PROGRAMA "The-Magitek-Project" /* nada sobre a pessoa, a versao ou o computador */
#define ESPERA 20                      /* segundos, do comeco ao fim */
#define RESPOSTA_MAIOR (4 << 20)

typedef struct { char *url, *corpo, *recebido, *veio; size_t n; } Pedido;
static SDL_atomic_t estado;

static bool junta(Pedido* p, const void* d, size_t n) {
  if (n > RESPOSTA_MAIOR - p->n) return false;
  char* novo = realloc(p->veio, p->n + n + 1);
  if (!novo) return false;
  memcpy(novo + p->n, d, n);
  p->veio = novo; p->n += n; novo[p->n] = 0;
  return true;
}

static Envio julga(const Pedido* p, long codigo) { return codigo == 200 && p->veio && strstr(p->veio, p->recebido) ? ENVIO_CHEGOU : ENVIO_FALHOU; }

#ifdef _WIN32
#include <winhttp.h>

static Envio manda(Pedido* p) {
  wchar_t url[600], casa[200], caminho[400];
  URL_COMPONENTS u = { .dwStructSize = sizeof u, .lpszHostName = casa, .dwHostNameLength = 200, .lpszUrlPath = caminho, .dwUrlPathLength = 400 };
  if (!MultiByteToWideChar(CP_UTF8, 0, p->url, -1, url, 600) || !WinHttpCrackUrl(url, 0, 0, &u)) return ENVIO_FALHOU;
  Uint32 t = SDL_GetTicks();
  Envio r = ENVIO_FALHOU;
  HINTERNET s = WinHttpOpen(L"" PROGRAMA, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
  HINTERNET c = s ? WinHttpConnect(s, casa, u.nPort, 0) : NULL;
  HINTERNET q = c ? WinHttpOpenRequest(c, L"POST", caminho, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, u.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : NULL;
  DWORD nao = WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION, n = (DWORD)strlen(p->corpo);
  if (q && WinHttpSetOption(q, WINHTTP_OPTION_DISABLE_FEATURE, &nao, sizeof nao) && WinHttpSetTimeouts(q, 5000, 5000, 5000, ESPERA * 1000)) {
    if (!WinHttpSendRequest(q, L"Content-Type: application/x-www-form-urlencoded\r\nAccept-Language: pt-BR", (DWORD)-1, p->corpo, n, n, 0)) {
      DWORD e = GetLastError(); /* achar o endereco e ligar tambem dao "tempo esgotado": na duvida, diz que ha duvida */
      r = e == ERROR_WINHTTP_TIMEOUT || e == ERROR_WINHTTP_CONNECTION_ERROR ? ENVIO_DUVIDA : ENVIO_FALHOU;
    } else {
      int sobra = ESPERA * 1000 - (int)(SDL_GetTicks() - t);
      r = ENVIO_DUVIDA;
      WinHttpSetTimeouts(q, 5000, 5000, 5000, sobra > 500 ? sobra : 500);
      DWORD codigo = 0, k = sizeof codigo;
      if (WinHttpReceiveResponse(q, NULL) && WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &codigo, &k, WINHTTP_NO_HEADER_INDEX)) {
        char d[8192];
        bool ok;
        while ((ok = WinHttpReadData(q, d, sizeof d, &k)) && k && (ok = junta(p, d, k)))
          if (SDL_GetTicks() - t > ESPERA * 1000) { ok = false; break; }
        if (ok) r = julga(p, (long)codigo);
      }
    }
  }
  if (q) WinHttpCloseHandle(q);
  if (c) WinHttpCloseHandle(c);
  if (s) WinHttpCloseHandle(s);
  return r;
}
#else
/* a libcurl do proprio sistema, aberta so na hora: o programa nao depende dela para abrir */
enum { O_ESCREVE_EM = 10001, O_URL = 10002, O_TEMPO = 13, O_CORPO = 10015, O_AGENTE = 10018, O_CABECAS = 10023, O_SEGUE = 52, O_CORPO_N = 60, O_LIGA_TEMPO = 78, O_SEM_SINAL = 99,
  O_PROTOCOLOS = 181, O_ESCREVE = 20011, I_CODIGO = 0x200002, I_SAIU = 0x20000c, P_HTTP = 1, P_HTTPS = 2 };

static size_t chega(char* d, size_t um, size_t n, void* p) { return junta(p, d, um * n) ? um * n : 0; }

static Envio manda(Pedido* p) {
  static const char* const nome[] = { "libcurl.so.4", "libcurl-gnutls.so.4", "libcurl.so" };
  void* b = NULL;
  for (size_t i = 0; i < SDL_arraysize(nome) && !b; i++) b = SDL_LoadObject(nome[i]);
  if (!b) return ENVIO_FALHOU;
  void* (*abre)(void) = (void* (*)(void))SDL_LoadFunction(b, "curl_easy_init");
  int (*poe)(void*, int, ...) = (int (*)(void*, int, ...))SDL_LoadFunction(b, "curl_easy_setopt");
  int (*vai)(void*) = (int (*)(void*))SDL_LoadFunction(b, "curl_easy_perform");
  int (*diz)(void*, int, ...) = (int (*)(void*, int, ...))SDL_LoadFunction(b, "curl_easy_getinfo");
  void (*fecha)(void*) = (void (*)(void*))SDL_LoadFunction(b, "curl_easy_cleanup");
  void* (*lista)(void*, const char*) = (void* (*)(void*, const char*))SDL_LoadFunction(b, "curl_slist_append");
  void (*solta)(void*) = (void (*)(void*))SDL_LoadFunction(b, "curl_slist_free_all");
  void* c = abre && poe && vai && diz && fecha && lista && solta ? abre() : NULL;
  if (!c) return ENVIO_FALHOU;
  void* h = lista(NULL, "Content-Type: application/x-www-form-urlencoded");
  h = lista(h, "Accept-Language: pt-BR");
  h = lista(h, "Expect:");
  Envio r = ENVIO_FALHOU;
  if (h && !poe(c, O_PROTOCOLOS, (long)(!strncmp(p->url, "https:", 6) ? P_HTTPS : P_HTTP)) && !poe(c, O_SEGUE, 0L) && !poe(c, O_TEMPO, (long)ESPERA) && !poe(c, O_URL, p->url)
      && !poe(c, O_CORPO_N, (long)strlen(p->corpo)) && !poe(c, O_CORPO, p->corpo) && !poe(c, O_AGENTE, PROGRAMA) && !poe(c, O_CABECAS, h) && !poe(c, O_ESCREVE, chega) && !poe(c, O_ESCREVE_EM, p)) {
    poe(c, O_LIGA_TEMPO, 15L);
    poe(c, O_SEM_SINAL, 1L);
    long codigo = 0, saiu = 0;
    int e = vai(c);
    diz(c, I_CODIGO, &codigo);
    diz(c, I_SAIU, &saiu);
    r = !e ? julga(p, codigo) : saiu > 0 ? ENVIO_DUVIDA : ENVIO_FALHOU;
  }
  solta(h);
  fecha(c);
  return r; /* a biblioteca fica aberta: soltar a libcurl no meio do programa nao e seguro */
}
#endif

static void joga_fora(Pedido* p) { if (p) { free(p->url); free(p->corpo); free(p->recebido); free(p->veio); free(p); } }

static int SDLCALL corre(void* d) {
  Pedido* p = d;
  Envio r = manda(p);
  joga_fora(p);
  SDL_AtomicSet(&estado, r);
  return 0;
}

static char* copia(const char* s) { size_t n = strlen(s) + 1; char* d = malloc(n); if (d) memcpy(d, s, n); return d; }

bool envio_comeca(const char* url, const char* corpo, const char* recebido) {
  if (SDL_AtomicGet(&estado) == ENVIO_INDO) return false;
  Pedido* p = calloc(1, sizeof *p);
  if (p) { p->url = copia(url); p->corpo = copia(corpo); p->recebido = copia(recebido); }
  if (!p || !p->url || !p->corpo || !p->recebido) { joga_fora(p); return false; }
  SDL_AtomicSet(&estado, ENVIO_INDO);
  SDL_Thread* t = SDL_CreateThread(corre, "chamado", p);
  if (!t) { joga_fora(p); SDL_AtomicSet(&estado, ENVIO_LIVRE); return false; }
  SDL_DetachThread(t);
  return true;
}

Envio envio_estado(void) {
  Envio e = (Envio)SDL_AtomicGet(&estado);
  if (e != ENVIO_INDO && e != ENVIO_LIVRE) SDL_AtomicSet(&estado, ENVIO_LIVRE);
  return e;
}
