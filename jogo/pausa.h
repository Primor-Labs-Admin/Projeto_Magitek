/* Pausa pelo botao Start e os tres pontos guardados (estado completo da partida), como no The Rainbow Shell.
 *
 * Aqui ficam a tela e a ficha de cada ponto (foto, lugar, data). Quem guarda, carrega e fecha e o programa principal. */
#ifndef JOGO_PAUSA_H
#define JOGO_PAUSA_H
#include <stdbool.h>
#include <stdint.h>

#define N_PONTOS 3
typedef enum { PA_NADA, PA_VOLTAR, PA_GUARDAR, PA_GUARDAR_E_SAIR, PA_CARREGAR, PA_MAPA, PA_CHAMADO, PA_INICIO } PedidoPausa;

void pausa_prepara(const char* pasta);
const char* pausa_arquivo(int ponto);      /* onde fica o estado; o anterior dele e o mesmo nome com .anterior */
bool pausa_tem(int ponto);                 /* -1: algum */
const uint32_t* pausa_foto(int ponto);     /* 256 x 224, ou NULL */
void pausa_rele(void);                     /* os arquivos mudaram */
/* Depois de guardar: escreve a ficha do ponto. crc = do estado; foto = 256 x 224 */
void pausa_ficha(int ponto, uint32_t crc, const uint32_t* foto, bool batalha);

bool pausa_pode(void);                     /* o Start abre a pausa nesta parte do jogo? */
void pausa_abre(bool so_carregar, bool partida); /* so_carregar: vem do menu inicial; partida: ha jogo aberto a perder */
void pausa_fecha(void);
bool pausa_aberta(void);
PedidoPausa pausa_quadro(uint32_t botoes, int* ponto);
void pausa_desenha(void);
#endif
