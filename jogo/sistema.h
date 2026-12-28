/* O que muda entre Linux e Windows. No Windows, o manifesto (windows/magitek.manifest) faz as funcoes comuns de arquivo
 * aceitarem caminhos em UTF-8, os mesmos que a SDL usa. */
#ifndef JOGO_SISTEMA_H
#define JOGO_SISTEMA_H
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#define NOMINMAX
#include <windows.h>
#include <direct.h>
#define lstat stat /* os atalhos de pasta do Windows ja aparecem negados ou como pasta */
#define PASTA_PESSOAL "USERPROFILE"
#define BARRAS "/\\"
static inline int cria_pasta(const char* c) { return _mkdir(c); }
/* o rename do Windows recusa quando o destino ja existe */
static inline int troca_arquivo(const char* de, const char* para) { return MoveFileExA(de, para, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ? 0 : -1; }
#else
#define PASTA_PESSOAL "HOME"
#define BARRAS "/"
static inline int cria_pasta(const char* c) { return mkdir(c, 0755); }
static inline int troca_arquivo(const char* de, const char* para) { return rename(de, para); }
#endif
/* o que vem depois da ultima barra */
static inline const char* nome_do_arquivo(const char* c) {
  const char* b = c;
  for (const char* p = c; *p; p++) if (strchr(BARRAS, *p)) b = p + 1;
  return b;
}
#endif
