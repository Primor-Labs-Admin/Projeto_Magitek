/* Gravador de partidas: guarda so os botoes de cada quadro e o ponto de partida, no formato dos pacotes da Bancada FF6
 * (tools/bancada_replay.py le o .zip). Tudo fica no computador do jogador; nada e enviado. */
#ifndef JOGO_GRAVADOR_H
#define JOGO_GRAVADOR_H
#include <stdbool.h>
#include <stdint.h>
/* Comeca um trecho. tipo: "srm" (ligou o jogo com save), "state" (carregou um estado) ou NULL (ligou sem save). */
void gravador_trecho(const char* pasta, const char* tipo, const uint8_t* inicio, int n);
/* Mods ligados na partida, "id=opcao,id=opcao": vao anotados no trecho, porque ele so se repete na mesma ROM trocada. */
void gravador_mods(const char* mods);
void gravador_motor(bool em_c); /* o C nao gasta tempo de processador: a gravacao dele so se repete nele */
void gravador_quadro(uint32_t botoes);
/* Fecha o pacote .zip com os trechos desta sessao. */
void gravador_fecha(const uint8_t* save, int n);
#endif
