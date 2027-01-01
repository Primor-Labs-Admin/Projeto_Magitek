/* Leitura dos dados do Final Fantasy VI: textos e retratos vem da ROM do jogador; o resto, da memoria do jogo. */
#ifndef JOGO_DADOS_H
#define JOGO_DADOS_H
#include <stdbool.h>
#include <stdint.h>

extern const uint8_t* rom; /* 3 MiB, sem cabecalho */
extern const uint8_t* ram; /* WRAM do jogo de verdade */
extern const uint8_t* ficha; /* de onde ler a equipe: a WRAM ou uma copia dela */

/* Letras que um mod de idioma acrescentou: [0] na fonte do menu, [1] na das conversas; "" = como no original. Trocar so junto com a ROM. */
typedef char Letras[2][256][5];
extern Letras letra_nova;
const char* letra_do_jogo(int c);         /* um codigo da fonte do jogo em UTF-8; "" se for simbolo */
/* As funcoes de texto devolvem um buffer rotativo: vale por algumas chamadas. */
const char* nome_item(int i);
const char* nome_magia(int i);
const char* nome_esper(int i);
const char* nome_monstro(int i);
const char* nome_lore(int i);
const char* nome_comando(int i);          /* comando de batalha: Fight, Magic... */
const char* nome_golpe(int i);            /* qualquer ataque: magia, esper, lore, danca, golpe de monstro */
const char* nome_inteiro(const char* curto); /* o nome aprovado de um golpe que a tabela do jogo encurta */
const char* nome_espada(int i);           /* tecnica de Cyan, 0 a 7; desc_ do mesmo jeito */
const char* nome_danca(int i);
const char* nome_raro(int i);
const char* desc_espada(int i);
const char* desc_blitz(int i);
const char* desc_lore(int i);
const char* desc_raro(int i);
const uint8_t* botoes_blitz(int i);       /* ate 10, na tabela do jogo; 1 = fim */
int golpe_da_danca(int i, int k);         /* k de 0 a 3 */
int golpe_da_raiva(int monstro, int k);   /* k de 0 a 1 */
int custo_golpe(int i);
const uint8_t* dados_item(int i);         /* os 30 bytes da ROM */
const char* texto_da_rom(uint32_t endereco, int n);
const char* desc_item(int i);
const char* desc_magia(int i);
const char* desc_esper(int i);
const char* bonus_esper(int i);
int tipo_bonus(int i);                    /* 0 outro, 1 PV, 2 PM, 3 vigor, 4 velocidade, 5 resistencia, 6 magia */
bool pode_usar(int ator, int item);
int classe_item(int i);                   /* 0 ferramenta, 1 arma, 2 armadura, 3 escudo, 4 elmo, 5 reliquia, 6 consumivel */
int forca_item(int i);                    /* ataque ou defesa */
int custo_magia(int i);
/* k de 0 a 4: magia ensinada e velocidade; false se vazio */
bool esper_ensina(int esper, int k, int* magia, int* velocidade);

typedef struct { int ator, retrato, nivel, pv, pvmax, pm, pmmax, estado, esper; char nome[8]; const uint8_t* d; bool atras; } Pessoa;
bool pessoa(int indice, Pessoa* p);         /* indice 0 a 15 na tabela $1600 */
int aprendizado(int ator, int magia);       /* 0 a 100 */
void retrato(int n, uint32_t* argb40x40);

/* texto que o menu original escreveu na sua tela */
const char* tela_texto(int base, int coluna, int linha, int n);
int tela_paleta(int base, int coluna, int linha);
bool nome_apagado(const char* nome, int largura); /* o menu original deixou este nome em cinza? */
#define TELA_LISTA 0x3849
#define TELA_FIXA 0x7849
#endif
