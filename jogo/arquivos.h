/* Os arquivos do jogo (filmes, mapas, sons): soltos na pasta, ou juntos num pacote PASTA.mgk ao lado dela (jogo/ferramentas/junta_dados.py).
   O arquivo solto vale mais que o do pacote: quem quer trocar um som ou uma folha so precisa por o arquivo na pasta. */
#ifndef JOGO_ARQUIVOS_H
#define JOGO_ARQUIVOS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool arq_tem(const char* caminho);
/* o arquivo inteiro na memoria (liberar com free), com um zero a mais no fim; NULL se nao ha */
uint8_t* arq_le(const char* caminho, size_t* n);
/* chama faz() com o nome de cada arquivo da pasta, solto ou no pacote; um nome pode vir duas vezes */
void arq_lista(const char* pasta, void (*faz)(const char* nome));
/* textura .mgt: cor em JPEG e recorte a parte. Pixels em 0xAARRGGBB (liberar com free) */
uint32_t* mgt_le(const uint8_t* d, size_t n, int* largura, int* altura);
/* quadro de dois lados (cor ja multiplicada | recorte) em JPEG: devolve 0xAARRGGBB com a cor multiplicada */
uint32_t* jpg_recorte(const uint8_t* d, size_t n, int* largura, int* altura);
#endif
