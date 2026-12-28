#ifndef MAGITEK_SPC_H
#define MAGITEK_SPC_H
/* O programa de som do jogo, em C: o que no console roda no processador de audio (SPC700). Toca as musicas e os
 * efeitos escrevendo nos registradores do chip que gera o som. Musicas, instrumentos e tabelas vem da ROM, enviados
 * pelo proprio jogo (magitek_c5.c), e ficam nos 64 KiB de memoria de som, nos mesmos lugares do original.
 *
 * Quem usa da a memoria e dois ganchos para os registradores $F0 a $FF, e chama mg_spc_run a intervalos curtos
 * (menos de 1 ms). Nada aqui espera em laco: quando o original esperaria, mg_spc_run volta e continua na proxima. */
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define MG_SPC_RAM 0x10000u
/* O que esta acontecendo, na hora em que acontece. E por aqui que se troca uma musica ou um efeito por outro som. */
typedef enum {
    MG_SPC_SONG_START,       /* a = musica, b = volume (0 a 255) */
    MG_SPC_SONG_RESUME,      /* a musica guardada volta de onde parou; a = musica, b = volume */
    MG_SPC_SONG_END,         /* todas as vozes chegaram ao fim: a musica nao se repete; a = musica */
    MG_SPC_SONG_STOP,        /* o jogo mandou parar; a = musica */
    MG_SPC_SONG_VOLUME,      /* a = novo volume, b = 0; nas subidas e descidas chega um aviso por degrau */
    MG_SPC_EFFECT_START,     /* a = efeito (0 a 255), b = lado (0 a 255, 128 = centro) */
    MG_SPC_EFFECT_SYSTEM,    /* um dos 16 sons fixos (cursor, erro...); a = qual */
    MG_SPC_EFFECT_END,       /* os efeitos em curso terminaram ou foram cortados */
    MG_SPC_EFFECT_VOLUME,    /* a = novo volume dos efeitos */
    MG_SPC_EFFECT_SIDE,      /* a = novo lado dos efeitos */
    MG_SPC_PAUSE             /* a = 1 pausa, 0 continua */
} MgSpcEvent;
typedef uint8_t (*MgSpcIn)(void *user, uint16_t reg);
typedef void (*MgSpcOut)(void *user, uint16_t reg, uint8_t value);
typedef void (*MgSpcTell)(void *user, MgSpcEvent what, unsigned a, unsigned b);
typedef struct {
    uint8_t *m;                          /* memoria de som, MG_SPC_RAM bytes */
    MgSpcIn in;
    MgSpcOut out;
    MgSpcTell tell;                      /* pode ser NULL */
    void *user;
    uint8_t mute_song, mute_effects, mute_system; /* o original segue contando, calado: as cenas que esperam a musica nao se perdem */
    /* o que segue e interno */
    uint8_t wait, after, kind, last, count, heard_song, heard_effects;
    uint16_t at;
    unsigned spent;
    uint32_t taken;                      /* quantas vezes ja leu e atendeu o que o jogo pos nas portas */
} MgSpc;

/* Console recem-ligado: espera o jogo enviar o programa e as tabelas. */
void mg_spc_power(MgSpc *s);
/* O programa ja esta na memoria: comeca do inicio dele. */
void mg_spc_boot(MgSpc *s);
/* A memoria e os registradores vem de um jogo em andamento, parado no laco principal do original ($0272). */
void mg_spc_adopt(MgSpc *s);
/* Faz o que ha para fazer agora e volta. Devolve quantos ciclos (de 1/1024000 s) o original levaria nisso, mais ou menos:
 * so depois deles se deve chamar de novo. Importa: com muitas vozes ele nao da conta, perde batidas do relogio, e a
 * musica anda um pouco mais devagar. */
unsigned mg_spc_run(MgSpc *s);
/* 1 no laco principal; 0 no meio de um envio ou da troca do tamanho do eco. */
int mg_spc_idle(const MgSpc *s);
/* Onde o processador original estaria agora, para o estado poder continuar nele; escreve tambem a pilha dele na memoria.
 * 0 se o C esta no meio de um envio. */
typedef struct { uint16_t pc; uint8_t sp, a, x; } MgSpcPlace;
int mg_spc_place(MgSpc *s, MgSpcPlace *to);
/* Cala ou solta as vozes na hora: da musica, dos efeitos e dos sons fixos. Pode ser chamada de dentro de um aviso. */
void mg_spc_mute(MgSpc *s, int song, int effects, int system);
/* O que esta tocando, para quem comeca a ouvir no meio. song = -1 se nada. */
typedef struct { int song; uint8_t song_level, effect_level, side, paused; } MgSpcNow;
MgSpcNow mg_spc_now(const MgSpc *s);
#ifdef __cplusplus
}
#endif
#endif
