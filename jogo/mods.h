/* Motor de mods do The Magitek Project.
 *
 * Mesmas regras do carregador do The Rainbow Shell (docs/MODS.md de la), em C e para a ROM do Final Fantasy III USA 1.0.
 * O programa le a ROM do jogador, aplica as trocas dos mods ligados na memoria e entrega o resultado ao nucleo. O arquivo
 * da ROM nunca e alterado, e um mod so guarda bytes novos, nunca trecho do jogo. Formato: docs/MODS.md. */
#ifndef JOGO_MODS_H
#define JOGO_MODS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MODS_ID 41
#define MODS_RELACOES 16
typedef struct { uint32_t onde, de; int n, passo; uint8_t* novos; uint8_t sha[32]; } Troca; /* novos = NULL: copia da ROM, a partir de `de` */
typedef struct { char id[MODS_ID], nome[64]; Troca* troca; int trocas; uint32_t vidro; char (*letras)[256][5]; } Opcao; /* vidro: 0 = nao muda; letras: [0] menu, [1] conversas, ou NULL */
typedef struct {
  char id[MODS_ID], nome[64], desc[600], origem[128];
  Opcao* opcao; int opcoes;
  char requer[MODS_RELACOES][MODS_ID], conflita[MODS_RELACOES][MODS_ID];
  int requeridos, conflitos;
  int escolha;       /* 0 = desligado */
  char erro[160];    /* por que nao entrou na partida, preenchido por mods_aplica */
} Mod;

extern Mod* mods;
extern int mods_n;
#define MODS_RECUSADOS 24
extern char mods_recusado[MODS_RECUSADOS][220]; /* pacotes e pastas que nao passaram na conferencia */
extern int mods_recusados;

/* Le os mods de cada pasta: pacotes .magimod e subpastas com mod.json. A ultima pasta e a
 * do jogador; as outras vem com o programa. Mantem as escolhas de quem continua la. */
void mods_le(const char* const* pastas, int n, const uint8_t* rom, size_t tam);
void mods_escolhe(const char* escolhas);              /* "id=opcao,id=opcao" ou uma por linha */
void mods_escolhas(char* s, size_t tam, char separa); /* so os ligados, no mesmo formato */
int mods_ligados(void);
/* Muda a opcao de um mod e resolve "requer" e "conflita". Em `diz` vai o que mudou junto, ou por que nao mudou. */
bool mods_muda(int mod, int opcao, char* diz, size_t tam);
void mods_relacoes(int mod, char* s, size_t tam);     /* "Precisa de: A. Conflita com: B." */
/* ROM nova com os mods ligados; `rom` fica como esta. Um mod entra inteiro ou nao entra. */
uint8_t* mods_aplica(const uint8_t* rom, size_t tam);
/* Quem roda o jogo pode recusar um mod: recebe a ROM limpa e a com os mods ate aqui, e devolve onde esta o que nao serve, ou -1. */
extern long (*mods_recusa)(const uint8_t* limpa, const uint8_t* nova);
uint32_t mods_vidro(void);                            /* cor pedida para a interface, ou 0 */
void mods_letras(char t[2][256][5]);                   /* letras novas dos mods que entraram; "" onde nada muda */
#define MODS_IDIOMA "idioma"                          /* o mod com este id e a escolha de idioma em Ajustes */
int mods_acha(const char* id);                        /* -1 se nao houver */
/* Confere um pacote e copia para a pasta. */
bool mods_instala(const char* pacote, const char* pasta, const uint8_t* rom, size_t tam, char* diz, size_t tam_diz);
#endif
