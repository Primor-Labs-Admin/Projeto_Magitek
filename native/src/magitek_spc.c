/* O programa de som (ver magitek_spc.h). Dezesseis vozes sobre oito do chip: 0 a 7 sao da musica, 8 a 15 dos efeitos,
 * que tomam emprestadas as vozes 4 a 7 do chip. `x` e o dobro do numero da voz e `BIT` o bit dela no chip.
 *
 * Memoria (enderecos do original):
 *   $00 deslocamento da musica   $02+x onde a voz esta lendo   $25+x duracao da nota   $26+x repeticao em curso
 *   $22 notas a ligar  $23 vozes soando  $24 notas a desligar  $45/$46 andamento  $51 volume da musica
 *   $52 vozes da musica em uso  $83 vozes de efeitos  $84 vozes de sons fixos  $53 a $60 eco, ruido, modulacao, ligadura
 *   $87 a $8A copias de EON, NON, PMON e FLG  $8B a $8E o pedido do jogo  $A5/$A6 volume geral da musica
 *   $A7/$A8 volume dos efeitos  $B1/$B2 lado dos efeitos  $B6/$B7 andamento geral  $BB/$BC tom geral
 *   $C6/$C7 musica guardada e atual  $D9/$DA vozes em pausa  $DB/$DC vozes com volume ou tom a reenviar
 *   $F600+x em diante: volume, lado, tom, vibrato e tremolo de cada voz. */
#include <string.h>
#include "magitek_spc.h"

enum { WAIT_NONE, WAIT_ECHO_OLD, WAIT_ECHO_NEW, WAIT_BLOCK, WAIT_FIRST, WAIT_NEXT, WAIT_MOVE_SIZE, WAIT_MOVE_FROM, WAIT_MOVE_TO,
       WAIT_LOADER, WAIT_LOADER_FIRST, WAIT_LOADER_NEXT };
enum { AFTER_MAIN, AFTER_MIDDLE, AFTER_BOOT, AFTER_SONG };
typedef enum { DONE, RESTART, BLOCKED } Outcome;
enum { NOTE_TIE = 0xa8, NOTE_REST = 0xb6, FIRST_COMMAND = 0xc4, VOICE_END = 0xeb, EFFECTS = 0x10, NO_SONG = 0xff };

/* lugares na memoria */
enum {
    PTR = 0x02, LENGTH = 0x25, LOOP = 0x26, KEY_ON = 0x22, SOUNDING = 0x23, KEY_OFF = 0x24,
    TEMPO = 0x45, TEMPO_COUNT = 0x47, EFFECT_COUNT = 0x48, ECHO_VOLUME = 0x4c, SONG_VOLUME = 0x51, SONG_VOICES = 0x52,
    HELD = 0x59, SLUR = 0x5b, SLUR_ON = 0x5d, LEGATO = 0x5f, OWN_VOLUME = 0x61, NOISE_RATE = 0x62, FEEDBACK = 0x75, MARK = 0x7b,
    EFFECT_VOICES = 0x83, SYSTEM_VOICES = 0x84, MODE = 0x85, MODE2 = 0x86, REQUEST = 0x8b, VOICE_BIT = 0x8f,
    LOOK = 0x90, DEST = 0x92, T0 = 0x98, T1 = 0x99, T2 = 0x9a, T3 = 0x9b, T4 = 0x9c, LEFT = 0xa0, OCTAVE = 0xa1, BYTE = 0xa2,
    VOICE = 0xa3, MUTED = 0xa4, SONG_LEVEL = 0xa5, EFFECT_LEVEL = 0xa7, SONG_FADE = 0xad, EFFECT_FADE = 0xaf, SIDE = 0xb1, SIDE_FADE = 0xb5,
    SPEED = 0xb6, SPEED_FADE = 0xba, TUNE = 0xbb, TUNE_FADE = 0xbf, WORK = 0xc0, WORK2 = 0xc2, SONG_TRACKS = 0xc4, LOOK_LOOP = 0xc5,
    KEPT_SONG = 0xc6, SONG = 0xc7, FADE_COUNT = 0xc8, LEVELS = 0xc9, PAUSED = 0xd9, NEW_VOLUME = 0xdb, NEW_PITCH = 0xdc, JUMPS = 0xdd,
    VIBRATO_DELAY = 0x110, TREMOLO_DELAY = 0x130, SLIDE = 0x150, VIBRATO = 0x151, TREMOLO = 0x170, PAN_SWING = 0x171, RAMP = 0x190,
    OCT = 0xf600, INSTRUMENT = 0xf601, VOLUME = 0xf620, VOLUME_STEP = 0xf640, PAN = 0xf660, PAN_STEP = 0xf680,
    VOLUME_FADE = 0xf6a0, PAN_FADE = 0xf6a1, VIBRATO_TIME = 0xf6c0, TREMOLO_TIME = 0xf6e0, SWING_TIME = 0xf700,
    SLIDE_TIME = 0xf720, TRANSPOSE = 0xf721, SAMPLE_TUNE = 0xf740, DETUNE = 0xf760, NOTE = 0xf761, SLIDE_STEP = 0xf780,
    SWING_STEP = 0xf7a0, VIBRATO_STEP = 0xf7c0, VIBRATO_NOW = 0xf7e0, TREMOLO_STEP = 0xf800, TREMOLO_NOW = 0xf820,
    VIBRATO_AT = 0xf840, TREMOLO_AT = 0xf860, SWING_AT = 0xf880, SLIDE_LOW = 0xf8a0, SLIDE_REST = 0xf8a1,
    BEND = 0xf8c0, PITCH = 0xf8e0, ADSR = 0xf900, PASS = 0xf920, TIMES = 0xf940, LOOP_START = 0xf980,
    /* tabelas que vem com o programa e com a musica */
    NOTE_TABLE = 0x178f, FILTERS = 0x17a8, LENGTHS = 0x17d1, SYSTEM_SOUNDS = 0x17df, ARGUMENTS = 0x18f9, CHIP_REGS = 0x1994, CHIP_FROM = 0x19a5,
    SAMPLE_TUNES = 0x1a00, SAMPLE_ADSR = 0x1a80, SONG_DATA = 0x1c00, EFFECT_TABLE = 0x2c00
};
/* registradores do processador e do chip */
enum { CONTROL = 0xf1, CHIP_AT = 0xf2, CHIP = 0xf3, PORT0 = 0xf4, PORT1, PORT2, PORT3, PERIOD0 = 0xfa, PERIOD1, PERIOD2, TICKS0 = 0xfd, TICKS1 = 0xfe };
enum { DSP_FLAGS = 0x6c, DSP_KEY_OFF = 0x5c, DSP_ECHO_AT = 0x6d, DSP_ECHO_SIZE = 0x7d };
#define M(a) (s->m[(uint16_t)(a)])
#define BIT M(VOICE_BIT)
#define BORROWED ((uint8_t)(M(EFFECT_VOICES) | M(SYSTEM_VOICES)))          /* vozes do chip que estao com os efeitos */

/* Ciclos que o original leva em cada coisa: medidos rodando os dois lado a lado (tools/descomp/confere_som.c, com -DMG_SPC_MEASURE). */
#define COSTS(X) X(STEP) X(REGS) X(METERS) X(GAME) X(BEAT) X(VOICE) X(FADE) X(SLIDE) X(SWING) X(SONG_FADE) X(MIX) X(TURN) X(SHAKE) X(BENT) \
    X(LOUD) X(TUNED) X(NOTE) X(COMMAND) X(PEEK) X(SAMPLE) X(SLIDE_NEW) X(REQUEST) X(EFFECT) X(STOP)
#define NAME(k) COST_##k,
enum { COSTS(NAME) COST_KINDS };
#undef NAME
#ifdef MG_SPC_MEASURE
unsigned mg_spc_counts[COST_KINDS]; const unsigned mg_spc_kinds = COST_KINDS;
#define NAME(k) #k,
const char *const mg_spc_names[] = { COSTS(NAME) };
#define SPEND(k) mg_spc_counts[COST_##k]++
#else
static const uint16_t cost[COST_KINDS] = { 228, 28, 462, 51, 70, 155, 58, 67, 23, 23, 74, 119, 119, 141, 272, 166, 497, 172, 108, 138, 396, 311, 475, 230 };
#define SPEND(k) s->spent += cost[COST_##k]
#endif

static unsigned word(const MgSpc *s, unsigned a){ return M(a) | (unsigned)M(a + 1) << 8; }
static void put(MgSpc *s, unsigned a, unsigned v){ M(a) = (uint8_t)v; M(a + 1) = (uint8_t)(v >> 8); }
static void add(MgSpc *s, unsigned a, unsigned v){ put(s, a, word(s, a) + v); }
static void on(MgSpc *s, unsigned a, unsigned bits){ M(a) |= (uint8_t)bits; }
static void off(MgSpc *s, unsigned a, unsigned bits){ M(a) &= (uint8_t)~bits; }
static void flag(MgSpc *s, unsigned a, unsigned bits, int set){ if(set) on(s, a, bits); else off(s, a, bits); }
static uint8_t in(MgSpc *s, unsigned reg){ return s->in(s->user, (uint16_t)reg); }
static void out(MgSpc *s, unsigned reg, unsigned v){ s->out(s->user, (uint16_t)reg, (uint8_t)v); }
static void tell(MgSpc *s, MgSpcEvent what, unsigned a, unsigned b){ if(s->tell) s->tell(s->user, what, a, b); }
static void chip(MgSpc *s, unsigned reg, unsigned v){ out(s, CHIP_AT, reg); out(s, CHIP, v); }
static uint8_t chip_read(MgSpc *s, unsigned reg){ out(s, CHIP_AT, reg); return in(s, CHIP); }
static void chip_change(MgSpc *s, unsigned reg, uint8_t v){ if(chip_read(s, reg) != v) out(s, CHIP, v); }
static uint8_t swap(unsigned v){ return (uint8_t)(v << 4 | (v & 0xff) >> 4); }
static unsigned high(unsigned a, unsigned b){ return a * b >> 8; }         /* parte alta do produto */
/* O volume geral mudou: um aviso por valor. */
static void level_tell(MgSpc *s, unsigned old){ if(M(SONG_LEVEL + 1) != old) tell(s, MG_SPC_SONG_VOLUME, M(SONG_LEVEL + 1), 0); }

/* ---- contas ---- */
/* Quanto somar por passo para andar `distance` (com sinal em `up`) no tempo de $8C. */
static unsigned slope(MgSpc *s, uint8_t distance, int up){
    unsigned time = M(REQUEST + 1), d = up ? distance : (uint8_t)-distance, v = (d / time) << 8 | (d % time << 8) / time;
    if(!up) v = -v & 0xffff;
    put(s, WORK, v);
    return v;
}
static uint8_t side_add(MgSpc *s, uint8_t offset, uint8_t side){           /* soma com sinal, sem passar de 0 nem de 255 */
    int v = side + (int8_t)offset;
    M(WORK) = offset;
    return (uint8_t)(v < 0 ? 0 : v > 0xff ? 0xff : v);
}
/* O tom da nota (em semitons), com a afinacao do instrumento e da voz: em $C0. */
static void pitch_find(MgSpc *s, uint8_t note){
    unsigned x = M(VOICE), base, v; uint8_t tune = (uint8_t)(M(SAMPLE_TUNE + x) + M(DETUNE + x)), fine = M(SAMPLE_TUNE + 1 + x);
    int shift = note / 12 - 4;
    M(OCTAVE) = note / 12;
    base = word(s, NOTE_TABLE + 2 * (note % 12)); put(s, WORK2, base);
    v = (base >> 8) * tune + high(base & 0xff, tune);
    if(fine) v = high(v >> 8 & 0xff, fine) + v;
    if(!(tune & 0x80)) v += base;
    v &= 0xffff;
    put(s, WORK, shift < 0 ? v >> -shift : v << shift);
}

/* ---- mandar ao chip ---- */
static void sample_out(MgSpc *s, unsigned x){                              /* o envelope do instrumento */
    unsigned reg = (x & 0xf) << 3 | 5;
    SPEND(SAMPLE);
    if(x < EFFECTS && BORROWED & BIT) return;
    chip(s, reg, M(ADSR + x)); chip(s, reg + 1, M(ADSR + 1 + x));
}
static void instrument_out(MgSpc *s, unsigned x){ chip(s, (x & 0xf) << 3 | 4, M(INSTRUMENT + x)); sample_out(s, x); }
static void volume_out(MgSpc *s, unsigned x){
    unsigned swing = M(TREMOLO_AT + 1 + x), y, a, i;
    SPEND(LOUD);
    M(T2) = 0x80;
    if(!(M(MODE) & 5) && !(BIT & M(SYSTEM_VOICES))){
        y = M(PAN + 1 + x);
        if(x >= EFFECTS) y = side_add(s, M(SIDE + 1) ^ 0x80, (uint8_t)y);
        M(T2) = (uint8_t)~side_add(s, M(SWING_AT + 1 + x), (uint8_t)y);
    }
    y = M(T3) = M(VOLUME + 1 + x);
    if(swing){
        a = high(y, swing << 1 & 0xff);
        if(swing & 0x80) y = a;
        else{ a = (a + y) & 0xff; y = a & 0x80 ? 0x7f : a; }
    }
    if(x < EFFECTS){
        y = high(M(SONG_LEVEL + 1), y);
        if(!(BIT & M(OWN_VOLUME))) y = high(M(SONG_VOLUME), y);
    }else y = high(BIT & M(SYSTEM_VOICES) ? 0xff : M(EFFECT_LEVEL + 1), y);
    M(T3) = (uint8_t)y;
    a = M(T2);
    for(i = 0; i < 2; i++){                                                /* esquerda e direita */
        y = high(a, M(T3));
        if(BIT & M(MUTED) || (x < EFFECTS ? s->mute_song : BIT & M(SYSTEM_VOICES) ? s->mute_system : s->mute_effects)) y = 0;
        M(LEVELS + M(T0)) = (uint8_t)y;
        chip_change(s, M(T1), (uint8_t)y);
        a = (uint8_t)~M(T2); M(T0) ^= 1; M(T1)++;
    }
}
static void pitch_out(MgSpc *s, unsigned x){
    unsigned v = (word(s, PITCH + x) + word(s, BEND + x)) & 0xffff, tune = M(TUNE + 1), t;
    SPEND(TUNED);
    put(s, T2, v);
    if(x < EFFECTS){
        t = (v >> 8) * tune; put(s, T4, t);
        t = (t + high(v & 0xff, tune)) & 0xffff;
        v = tune & 0x80 ? t : (t * 2 + v) & 0xffff;
    }
    chip_change(s, M(T1), (uint8_t)v);
    chip_change(s, M(T1) + 1u, (uint8_t)(v >> 8));
}
static void echo_mix(MgSpc *s){ M(0x87) = (uint8_t)((~BORROWED & M(0x53)) | M(0x54)); }
static void noise_mix(MgSpc *s){
    M(T0) = M(0x56) & 0xfe;
    M(0x8a) = (uint8_t)((M(0x8a) & 0xe0) | M(M(0x56) ? NOISE_RATE + 1 : NOISE_RATE));
    M(0x88) = (uint8_t)((~BORROWED & M(0x55)) | M(T0));
}
static void modulation_mix(MgSpc *s){ M(0x89) = (uint8_t)((~BORROWED & M(0x57)) | M(0x58)); }
static unsigned group(unsigned x){ return x >= EFFECTS; }                  /* as mascaras vem aos pares: musica, efeitos */
static void echo_set(MgSpc *s, unsigned x, int v){ flag(s, 0x53 + group(x), BIT, v); echo_mix(s); }
static void noise_set(MgSpc *s, unsigned x, int v){ flag(s, 0x55 + group(x), BIT, v); noise_mix(s); }
static void modulation_set(MgSpc *s, unsigned x, int v){ flag(s, 0x57 + group(x), BIT, v); modulation_mix(s); }
static void slur_off(MgSpc *s, unsigned x){ off(s, SLUR + group(x), BIT); }
static void legato_off(MgSpc *s, unsigned x){ off(s, LEGATO + group(x), BIT); }
/* A voz acabou, ou vai mudar de dono. */
static void voice_stop(MgSpc *s, unsigned x){
    SPEND(STOP);
    if(x < EFFECTS) off(s, SONG_VOICES, BIT);
    else{ off(s, EFFECT_VOICES, BIT); off(s, SYSTEM_VOICES, BIT); off(s, SLUR_ON, BIT); }
    noise_set(s, x, 0); modulation_set(s, x, 0); echo_set(s, x, 0);
}
static void voice_clear(MgSpc *s, unsigned x){
    static const uint16_t zero[] = { SLIDE, SLIDE_STEP, SLIDE_STEP + 1, SLIDE_LOW, VIBRATO, TREMOLO, PAN_SWING, SWING_AT, SWING_AT + 1, DETUNE, TRANSPOSE };
    unsigned i;
    M(LOOP + x) = (uint8_t)(2 * x);
    for(i = 0; i < sizeof zero / sizeof *zero; i++) M(zero[i] + x) = 0;
    M(LENGTH + x) = 1;
}

/* ---- vibrato, tremolo e balanco ---- */
/* Passo por tempo de uma oscilacao, a partir da profundidade: em $98. */
static void swing_step(MgSpc *s, uint8_t depth){
    unsigned v = (depth & 0x3fu) + 1, time = M(T0);
    if(time) v = (v / time) << 8 | (v % time << 8) / time;
    v >>= 2; if(!v) v = 1;
    put(s, T0, v << 2);
}
/* Com espera antes, a oscilacao comeca com um quarto da forca e cresce. Devolve a marca desse crescimento. */
static uint8_t swing_begin(MgSpc *s, uint8_t delay){
    unsigned v = word(s, T0); uint8_t mark = M(RAMP + M(VOICE)) & 0x70;
    if(delay){ v >>= 2; mark |= 7; }
    if(M(BYTE) >= 0x80 && M(BYTE) < 0xc0) v = -v;                          /* so para baixo */
    put(s, T0, v);
    return mark;
}
static void vibrato_begin(MgSpc *s, unsigned x){
    put(s, BEND + x, 0); put(s, VIBRATO_AT + x, 0);
    M(VIBRATO_TIME + 1 + x) = M(VIBRATO_TIME + x);
    put(s, T0, word(s, VIBRATO_STEP + x));
    M(VIBRATO_DELAY + 1 + x) = M(VIBRATO_DELAY + x);
    M(RAMP + x) = swing_begin(s, M(VIBRATO_DELAY + x));
    put(s, VIBRATO_NOW + x, word(s, T0));
}
static void tremolo_begin(MgSpc *s, unsigned x){
    put(s, TREMOLO_AT + x, 0);
    M(TREMOLO_TIME + 1 + x) = M(TREMOLO_TIME + x);
    put(s, T0, word(s, TREMOLO_STEP + x));
    M(TREMOLO_DELAY + 1 + x) = M(TREMOLO_DELAY + x);
    M(RAMP + x) = swing_begin(s, M(TREMOLO_DELAY + x));
    put(s, TREMOLO_NOW + x, word(s, T0));
}
/* Chegou ao fim de um lado: inverte o passo ($C0), ainda crescendo se `grow` nao acabou. Os dois bits altos do pedido
 * dizem se oscila para cima, para baixo ou para os dois lados. */
static unsigned swing_turn(MgSpc *s, uint8_t grow){
    unsigned kind = M(BYTE) >> 6, step; int down;
    SPEND(TURN);
    M(T2) = 0;
    if(kind < 3){
        put(s, WORK, -word(s, WORK));
        if(!grow) return word(s, WORK);
        M(T2) = (uint8_t)(grow - 1);
        down = M(WORK + 1) >> 7;
        if(down != (kind == 2)) return word(s, WORK);
        step = word(s, T0) >> 2; if(kind == 2) step = -step;
        put(s, T0, step);
        return (word(s, T0) + word(s, WORK)) & 0xffff;
    }
    if(grow){
        M(T2) = (uint8_t)(grow - 1);
        if(M(WORK + 1) & 0x80) put(s, WORK, -word(s, WORK));
        put(s, T0, word(s, T0) >> 2);
        add(s, WORK, word(s, T0));
        if(M(WORK2) & 0x80) return word(s, WORK);
    }
    put(s, WORK, -word(s, WORK));
    return word(s, WORK);
}
static void vibrato_step(MgSpc *s, unsigned x){
    unsigned v, depth, bend;
    SPEND(SHAKE);
    put(s, WORK, word(s, VIBRATO_NOW + x));
    v = (word(s, VIBRATO_AT + x) + word(s, WORK)) & 0xffff;
    put(s, WORK2, v);
    M(VIBRATO_AT + x) = (uint8_t)v;
    if(v >> 8 != M(VIBRATO_AT + 1 + x)){
        SPEND(BENT);
        M(VIBRATO_AT + 1 + x) = (uint8_t)(v >> 8);
        v = v << 1 & 0xffff; put(s, WORK2, v);
        depth = word(s, PITCH + x) * 15 >> 8 & 0xffff; put(s, T0, depth);  /* 15/256 do tom, para cada lado */
        bend = (depth >> 8) * (v >> 8) + high(depth & 0xff, v >> 8) + high(depth >> 8, v & 0xff);
        if(v & 0x8000) bend -= depth;
        put(s, T2, bend);
        if(word(s, BEND + x) != word(s, T2)){ put(s, BEND + x, bend); on(s, NEW_PITCH, BIT); }
    }
    if(!--M(VIBRATO_TIME + 1 + x)){
        put(s, T0, word(s, VIBRATO_STEP + x));
        M(WORK2) = M(WORK + 1); M(T3) = M(RAMP + x) & 0x70;
        put(s, VIBRATO_NOW + x, swing_turn(s, M(RAMP + x) & 7));
        M(RAMP + x) = M(T2) | M(T3);
        M(VIBRATO_TIME + 1 + x) = M(VIBRATO_TIME + x);
    }
}
static void tremolo_step(MgSpc *s, unsigned x){
    unsigned v;
    SPEND(SHAKE);
    put(s, WORK, word(s, TREMOLO_NOW + x)); M(WORK2) = M(WORK + 1);
    v = (word(s, TREMOLO_AT + x) + word(s, WORK)) & 0xffff;
    if(v >> 8 != M(TREMOLO_AT + 1 + x)) on(s, NEW_VOLUME, BIT);
    put(s, TREMOLO_AT + x, v);
    if(!--M(TREMOLO_TIME + 1 + x)){
        put(s, T0, word(s, TREMOLO_STEP + x));
        M(T3) = M(RAMP + x) & 7;
        put(s, TREMOLO_NOW + x, swing_turn(s, M(RAMP + x) >> 4 & 7));
        M(RAMP + x) = swap(M(T2)) | M(T3);
        M(TREMOLO_TIME + 1 + x) = M(TREMOLO_TIME + x);
    }
}
/* A cada passo, em toda voz que soa: oscilacoes, e reenvio do que mudou. */
static void voice_step(MgSpc *s, unsigned x){
    SPEND(MIX);
    if(M(VIBRATO + x)){ M(BYTE) = M(VIBRATO + x); if(!M(VIBRATO_DELAY + 1 + x)) vibrato_step(s, x); }
    if(M(TREMOLO + x)){ M(BYTE) = M(TREMOLO + x); if(!M(TREMOLO_DELAY + 1 + x)) tremolo_step(s, x); }
    if(!word(s, NEW_VOLUME)) return;
    M(T0) = x & 0xf; M(T1) = (uint8_t)((x & 0xf) << 3);
    if(BIT & M(NEW_VOLUME)){ off(s, NEW_VOLUME, BIT); volume_out(s, x); }
    if(BIT & M(NEW_PITCH)){ off(s, NEW_PITCH, BIT); M(T1) |= 2; pitch_out(s, x); }
}

/* ---- subidas e descidas ---- */
/* Soma o passo a um valor de 16 bits; a parte alta mudou? */
static int ramp(MgSpc *s, unsigned value, unsigned step){
    uint8_t old = M(value + 1);
    SPEND(FADE);
    add(s, value, word(s, step));
    return M(value + 1) != old;
}
static void voice_ramps(MgSpc *s, unsigned x){                             /* a cada tempo da musica */
    unsigned low, v;
    if(M(VIBRATO_DELAY + 1 + x)) M(VIBRATO_DELAY + 1 + x)--;
    if(M(TREMOLO_DELAY + 1 + x)) M(TREMOLO_DELAY + 1 + x)--;
    if(M(VOLUME_FADE + x)){ M(VOLUME_FADE + x)--; put(s, T0, word(s, VOLUME + x)); if(ramp(s, VOLUME + x, VOLUME_STEP + x)) on(s, NEW_VOLUME, BIT); }
    if(M(PAN_FADE + x)){ M(PAN_FADE + x)--; put(s, T0, word(s, PAN + x)); if(ramp(s, PAN + x, PAN_STEP + x)) on(s, NEW_VOLUME, BIT); }
    M(T0) = M(SLIDE_LOW + x); M(T1) = M(SLIDE_STEP + x); M(T2) = M(SLIDE_STEP + 1 + x);
    if(M(T0) | M(T1) | M(T2)){                                             /* escorrega ate a nota seguinte */
        SPEND(SLIDE);
        if(!--M(SLIDE_TIME + x)) M(SLIDE_STEP + x) = M(SLIDE_STEP + 1 + x) = M(SLIDE_LOW + x) = 0;
        low = (M(SLIDE_REST + x) | (unsigned)M(PITCH + x) << 8) + word(s, T0);
        v = M(T2) + M(PITCH + 1 + x) + (low >> 16);
        M(SLIDE_REST + x) = (uint8_t)low; M(PITCH + x) = (uint8_t)(low >> 8); M(PITCH + 1 + x) = (uint8_t)v;
        on(s, NEW_PITCH, BIT);
    }
    if(M(PAN_SWING + x)){
        SPEND(SWING);
        put(s, T0, word(s, SWING_STEP + x)); M(T2) = M(SWING_AT + 1 + x);
        if(ramp(s, SWING_AT + x, SWING_STEP + x)) on(s, NEW_VOLUME, BIT);
        if(!--M(SWING_TIME + 1 + x)){
            put(s, T0, -word(s, T0)); put(s, SWING_STEP + x, word(s, T0));
            M(SWING_TIME + 1 + x) = M(SWING_TIME + x);
        }
    }
}
static void song_ramps(MgSpc *s){
    unsigned x;
    SPEND(SONG_FADE);
    if(M(0x49)){ M(0x49)--; ramp(s, TEMPO, 0x4a); }
    if(M(0x50)){ M(0x50)--; ramp(s, ECHO_VOLUME, 0x4e); }
    if(M(0x78)){ M(0x78)--; ramp(s, FEEDBACK, 0x79); }
    if(M(0x77)){ M(0x77)--; for(x = 0x10; x; x -= 2){ put(s, T0, word(s, 0xfe + x)); ramp(s, 0x63 + x, T0); } }
}
static void stop(MgSpc *s, unsigned what);
static void game_ramps(MgSpc *s){                                          /* as que o jogo pede, a cada sete passos */
    uint8_t old = M(SONG_LEVEL + 1);
    SPEND(GAME);
    if(M(SONG_FADE)){ M(SONG_FADE)--; if(ramp(s, SONG_LEVEL, 0xa9)) on(s, NEW_VOLUME, M(SONG_VOICES)); level_tell(s, old); }
    if(M(EFFECT_FADE)){
        if(ramp(s, EFFECT_LEVEL, 0xab)){ on(s, NEW_VOLUME, M(EFFECT_VOICES)); tell(s, MG_SPC_EFFECT_VOLUME, M(EFFECT_LEVEL + 1), 0); }
        if(!--M(EFFECT_FADE) && !M(EFFECT_LEVEL + 1)){ M(EFFECT_LEVEL + 1) = 0xff; M(REQUEST) = 0xf2; stop(s, 0xf2); }   /* sumiram: corta */
    }
    if(M(SIDE_FADE)){ M(SIDE_FADE)--; if(ramp(s, SIDE, 0xb3)){ on(s, NEW_VOLUME, M(EFFECT_VOICES)); tell(s, MG_SPC_EFFECT_SIDE, M(SIDE + 1), 0); } }
    if(M(SPEED_FADE)){ M(SPEED_FADE)--; ramp(s, SPEED, 0xb8); }
    if(M(TUNE_FADE)){ M(TUNE_FADE)--; if(ramp(s, TUNE, 0xbd)) on(s, NEW_PITCH, M(SONG_VOICES)); }
}

/* ---- ler a musica ---- */
static uint8_t fetch(MgSpc *s, unsigned x){
    uint8_t v = M(BYTE) = M(word(s, PTR + x));
    add(s, PTR + x, 1);
    return v;
}
static void jump(MgSpc *s, unsigned x, unsigned to){ put(s, PTR + x, to + word(s, 0)); }  /* os enderecos da musica sao relativos a ela */
static unsigned effect_part(MgSpc *s, uint8_t effect, unsigned part){      /* cada efeito tem duas partes, de uma voz cada */
    unsigned at = EFFECT_TABLE + part + 4u * effect;
    put(s, DEST, at);
    return word(s, at);
}
/* A repeticao mais interna acabou: volta a de fora. Sao quatro lugares por voz. */
static void loop_leave(MgSpc *s, unsigned at, unsigned x){ if(--M(at) == (uint8_t)(2 * x - 1)) M(at) += 4; }

/* Olha para a frente, sem tocar nada: qual a proxima nota? Decide se a atual emenda nela. */
static uint8_t peek(MgSpc *s, unsigned x){
    unsigned at, to, depth; uint8_t v, n;
    put(s, LOOK, word(s, PTR + x)); M(LOOK_LOOP) = M(LOOP + x);
    for(;;){
        SPEND(PEEK);
        at = word(s, LOOK); v = M(at);
        if(v < FIRST_COMMAND) return v;
        put(s, LOOK, ++at); at &= 0xffff;
        switch(v){
        case VOICE_END: return v;
        case 0xf6: put(s, LOOK, word(s, at) + word(s, 0)); break;
        case 0xe3:                                                         /* fim da repeticao */
            depth = M(LOOK_LOOP);
            if(M(TIMES + depth) == 1) loop_leave(s, LOOK_LOOP, x);
            else put(s, LOOK, word(s, LOOP_START + (2 * depth & 0xff)));
            break;
        case 0xf5:                                                         /* sai na passagem marcada */
            depth = M(LOOK_LOOP);
            if(M(PASS + depth) != M(at)){ put(s, LOOK, at + 3); break; }
            if(M(TIMES + depth) == 1) loop_leave(s, LOOK_LOOP, x);
            put(s, LOOK, word(s, at + 1) + word(s, 0));
            break;
        case 0xe5: slur_off(s, x); break;
        case 0xe7: legato_off(s, x); break;
        case 0xdc: slur_off(s, x); legato_off(s, x); break;
        case 0xe9: case 0xea:                                              /* muda para outro efeito: a nota nao emenda */
            to = effect_part(s, M(at), v == 0xe9 ? 0 : 2); put(s, LOOK, to);
            if(to >> 8) return VOICE_END;
            break;
        default: n = M(ARGUMENTS + v - FIRST_COMMAND); put(s, LOOK, at + n);
        }
    }
}

/* ---- os comandos da musica ---- */
static void volume_set(MgSpc *s, unsigned x, uint8_t v){ put(s, VOLUME + x, (v & 0x7fu) << 8); on(s, NEW_VOLUME, BIT); M(VOLUME_FADE + x) = 0; }
static void pan_set(MgSpc *s, unsigned x, uint8_t v){ put(s, PAN + x, (v << 1 & 0xffu) << 8); on(s, NEW_VOLUME, BIT); M(PAN_FADE + x) = 0; }
/* Leva o valor em `value` ate `to` em `time` tempos. */
static void fade_to(MgSpc *s, unsigned fade, unsigned value, unsigned step, uint8_t to){
    uint8_t d = (uint8_t)(to - M(value + 1));
    if(!d) M(fade) = 0; else put(s, step, slope(s, d, to >= M(value + 1)));
}
static void tempo_set(MgSpc *s, uint8_t v){ put(s, TEMPO, (unsigned)v << 8); M(0x49) = 0; }
static uint8_t halve(MgSpc *s, uint8_t v){ return (uint8_t)(v >> 1 | (M(BYTE) & 0x80)); }
static void echo_volume_set(MgSpc *s, uint8_t v){ put(s, ECHO_VOLUME, (unsigned)halve(s, v) << 8); M(0x50) = 0; }
/* O mesmo que fade_to para valores com sinal. */
static uint8_t signed_gap(uint8_t to, uint8_t from, int *up){ to ^= 0x80; from ^= 0x80; *up = to >= from; return (uint8_t)(to - from); }

static void vibrato_set(MgSpc *s, unsigned x, uint8_t delay){
    M(VIBRATO_DELAY + x) = delay;
    M(VIBRATO_TIME + x) = M(T0) = fetch(s, x);
    M(VIBRATO + x) = fetch(s, x);
    swing_step(s, M(BYTE)); put(s, VIBRATO_STEP + x, word(s, T0));
    vibrato_begin(s, x);
}
static void tremolo_set(MgSpc *s, unsigned x, uint8_t delay){
    M(TREMOLO_DELAY + x) = delay;
    M(TREMOLO_TIME + x) = M(T0) = fetch(s, x);
    M(TREMOLO + x) = fetch(s, x);
    swing_step(s, M(BYTE)); put(s, TREMOLO_STEP + x, word(s, T0));
    tremolo_begin(s, x);
}
static void pan_swing_set(MgSpc *s, unsigned x, uint8_t v){ M(PAN_SWING + x) = v; put(s, SWING_AT + x, 0); }
static void pan_swing_begin(MgSpc *s, unsigned x, uint8_t time){
    unsigned v, half; int left;
    if(++time){ time &= 0xfe; if(!time) time = 2; half = time >> 1; }
    else half = 0x80;                                                      /* 255: um tempo inteiro de 256 */
    M(SWING_TIME + x) = time; M(SWING_TIME + 1 + x) = (uint8_t)half;
    v = fetch(s, x); left = v >> 7; v &= 0x7f; if(left) v ^= 0x7f;
    if(half < 0x80){ v = (v / half) << 8 | (v % half << 8) / half; if(!v) v = 1; }
    if(left) v = -v;
    put(s, T0, v); put(s, SWING_STEP + x, v);
    pan_swing_set(s, x, M(BYTE));
}
static void instrument_set(MgSpc *s, unsigned x, uint8_t v){
    unsigned y = v << 1 & 0xff;
    M(INSTRUMENT + x) = v;
    put(s, SAMPLE_TUNE + x, word(s, SAMPLE_TUNES + y));
    put(s, ADSR + x, word(s, SAMPLE_ADSR + y));
    if(x < EFFECTS) off(s, OWN_VOLUME, BIT);
}
static void envelope_set(MgSpc *s, unsigned x, unsigned at, unsigned keep, unsigned bits){
    M(BYTE) = (uint8_t)bits;
    M(at + x) = (uint8_t)((M(at + x) & keep) | bits | (at == ADSR ? 0x80 : 0));
    sample_out(s, x);
}
static void filters_set(MgSpc *s, uint8_t which){                          /* os oito coeficientes do eco */
    unsigned y = 8 * ((which & 3u) + 1), i; int up; uint8_t d, time = M(REQUEST + 1);
    for(i = 0x10; i; i -= 2, y--){
        if(!time){ M(0x64 + i) = M(FILTERS + y); continue; }
        M(0x63 + i) = 0; M(T0) = M(0x64 + i) ^ 0x80;
        d = signed_gap(M(FILTERS + y), M(0x64 + i), &up);
        put(s, 0xfe + i, slope(s, d, up));
    }
}
static void loop_begin(MgSpc *s, unsigned x, uint8_t times){
    unsigned y;
    if(++M(LOOP + x) == (uint8_t)(2 * x + 4)) M(LOOP + x) -= 4;
    y = M(LOOP + x);
    M(TIMES + y) = times ? (uint8_t)(times + 1) : 0;                       /* 0: para sempre */
    if(x < EFFECTS) M(PASS + y) = 1;
    put(s, LOOP_START + (2 * y & 0xff), word(s, PTR + x));
}
static void loop_end(MgSpc *s, unsigned x){
    unsigned y = M(LOOP + x);
    if(x < EFFECTS) M(PASS + y)++;
    if(M(TIMES + y) == 1){ loop_leave(s, LOOP + x, x); return; }
    if(M(TIMES + y)) M(TIMES + y)--;
    put(s, PTR + x, word(s, LOOP_START + (2 * y & 0xff)));
}
static void loop_break(MgSpc *s, unsigned x, uint8_t pass){                /* na passagem marcada, continua em outro lugar */
    unsigned y = M(LOOP + x);
    M(T2) = pass; M(T0) = fetch(s, x); M(T1) = fetch(s, x);
    if(M(PASS + y) != pass) return;
    if(M(TIMES + y) == 1) loop_leave(s, LOOP + x, x);
    jump(s, x, word(s, T0));
}
/* Executa o comando `v`; devolve 0 se a voz acabou. */
static int song_command(MgSpc *s, unsigned x, uint8_t v){
    uint8_t a = 0, to; int up; unsigned at;
    SPEND(COMMAND);
    if(M(ARGUMENTS + v - FIRST_COMMAND)) a = fetch(s, x);
#define TIMED(place) M(place) = M(REQUEST + 1) = a; to = fetch(s, x)       /* o primeiro argumento e o tempo; o segundo, o valor */
    switch(v){
    case 0xc4: volume_set(s, x, a); break;
    case 0xc5: TIMED(VOLUME_FADE + x); to &= 0x7f; if(a) fade_to(s, VOLUME_FADE + x, VOLUME + x, VOLUME_STEP + x, to); else volume_set(s, x, to); break;
    case 0xc6: pan_set(s, x, a); break;
    case 0xc7: TIMED(PAN_FADE + x); if(a) fade_to(s, PAN_FADE + x, PAN + x, PAN_STEP + x, (uint8_t)(to << 1)); else pan_set(s, x, to); break;
    case 0xc8: M(SLIDE_TIME + x) = (uint8_t)(a + 1); M(SLIDE + x) = fetch(s, x); break;
    case 0xc9: vibrato_set(s, x, a); break;
    case 0xca: M(VIBRATO + x) = a; put(s, BEND + x, 0); break;
    case 0xcb: tremolo_set(s, x, a); break;
    case 0xcc: M(TREMOLO + x) = a; put(s, TREMOLO_AT + x, 0); break;
    case 0xcd: pan_swing_begin(s, x, a); break;
    case 0xce: pan_swing_set(s, x, a); break;
    case 0xcf: M(NOISE_RATE + group(x)) = a & 0x1f; noise_mix(s); break;
    case 0xd0: noise_set(s, x, 1); break;
    case 0xd1: noise_set(s, x, 0); break;
    case 0xd2: modulation_set(s, x, 1); break;
    case 0xd3: modulation_set(s, x, 0); break;
    case 0xd4: echo_set(s, x, 1); break;
    case 0xd5: echo_set(s, x, 0); break;
    case 0xd6: M(OCT + x) = a; break;
    case 0xd7: M(OCT + x)++; break;
    case 0xd8: M(OCT + x)--; break;
    case 0xd9: M(TRANSPOSE + x) = a; break;
    case 0xda: M(TRANSPOSE + x) += a; break;
    case 0xdb: M(DETUNE + x) = a; break;
    case 0xdc: instrument_set(s, x, a); break;
    case 0xdd: envelope_set(s, x, ADSR, 0x70, a & 0x0fu); break;           /* ataque */
    case 0xde: envelope_set(s, x, ADSR, 0x0f, (a & 7u) << 4); break;       /* queda */
    case 0xdf: envelope_set(s, x, ADSR + 1, 0x1f, (a & 7u) << 5); break;   /* sustentacao */
    case 0xe0: envelope_set(s, x, ADSR + 1, 0xe0, a & 0x1fu); break;       /* e a queda dela */
    case 0xe1: put(s, ADSR + x, word(s, SAMPLE_ADSR + (M(INSTRUMENT + x) << 1 & 0xff))); sample_out(s, x); break;
    case 0xe2: loop_begin(s, x, a); break;
    case 0xe3: loop_end(s, x); break;
    case 0xe4: on(s, SLUR + group(x), BIT); off(s, SLUR_ON + group(x), BIT); legato_off(s, x); break;
    case 0xe6: on(s, LEGATO + group(x), BIT); slur_off(s, x); break;
    case 0xe5: case 0xe7: break;                                           /* so valem ao olhar para a frente */
    case 0xe8: M(LENGTH + x) = a; break;
    case 0xe9: case 0xea:
        at = effect_part(s, a, v == 0xe9 ? 0 : 2); put(s, PTR + x, at);
        if(at >> 8) break;
        voice_stop(s, x); return 0;
    case 0xf0: tempo_set(s, a); break;
    case 0xf1: TIMED(0x49); if(a) fade_to(s, 0x49, TEMPO, 0x4a, to); else tempo_set(s, to); break;
    case 0xf2: echo_volume_set(s, a); break;
    case 0xf3: TIMED(0x50);
        if(!a){ echo_volume_set(s, to); break; }
        to = signed_gap(halve(s, to), M(ECHO_VOLUME + 1), &up);
        if(to) put(s, 0x4e, slope(s, to, up)); else M(0x50) = 0;
        break;
    case 0xf4: M(SONG_VOLUME) = a; break;
    case 0xf5: loop_break(s, x, a); break;
    case 0xf6: jump(s, x, a | (unsigned)fetch(s, x) << 8); break;
    case 0xf7: TIMED(0x78);
        if(!a) M(FEEDBACK + 1) = to; else{ to = signed_gap(to, M(FEEDBACK + 1), &up); put(s, 0x79, slope(s, to, up)); }
        break;
    case 0xf8: TIMED(0x77); filters_set(s, to); break;
    case 0xf9: M(MARK)++; break;                                           /* marca que o jogo le: e aqui que as cenas acertam o passo */
    case 0xfa: M(MARK) = 0; break;
    case 0xfb: on(s, OWN_VOLUME, BIT); break;
    case 0xfc: at = a | (unsigned)fetch(s, x) << 8; if(BIT & M(JUMPS)){ off(s, JUMPS, BIT); jump(s, x, at); } break;
    default: voice_stop(s, x); return 0;
    }
#undef TIMED
    return 1;
}

/* ---- notas ---- */
static void note_begin(MgSpc *s, unsigned x, uint8_t note){                /* 0 a 11, na oitava da voz */
    int fresh = 1; unsigned g = group(x);
    SPEND(NOTE);
    M(BYTE) = note;
    M(NOTE + x) = (uint8_t)(M(OCT + x) * 12 + note + M(TRANSPOSE + x) - 10);
    pitch_find(s, M(NOTE + x)); put(s, PITCH + x, word(s, WORK));
    if(M(VIBRATO + x)){ M(BYTE) = M(VIBRATO + x); vibrato_begin(s, x); }
    if(M(TREMOLO + x)){ M(BYTE) = M(TREMOLO + x); tremolo_begin(s, x); }
    put(s, BEND + x, 0); put(s, TREMOLO_AT + x, 0); M(SLIDE_STEP + x) = M(SLIDE_STEP + 1 + x) = 0;
    if(!g){ on(s, SOUNDING, BIT); if(BORROWED & BIT) return; }             /* conta, mas quem soa e o efeito */
    if(!(BIT & M(LEGATO + g)) && BIT & M(SLUR + g)){                       /* ligadura: so a primeira nota ataca */
        fresh = !(BIT & M(SLUR_ON + g));
        on(s, SLUR_ON + g, BIT);
    }
    if(fresh) on(s, KEY_ON, BIT);
    on(s, NEW_VOLUME, BIT); on(s, NEW_PITCH, BIT);
    instrument_out(s, x);
}
/* Escorregar ate a nota `SLIDE` semitons acima ou abaixo. */
static void slide_begin(MgSpc *s, unsigned x){
    unsigned v, time = M(SLIDE_TIME + x), from; int up;
    if(!M(SLIDE + x)) return;
    SPEND(SLIDE_NEW);
    M(NOTE + x) += M(SLIDE + x);
    pitch_find(s, M(NOTE + x));
    from = word(s, PITCH + x); up = word(s, WORK) >= from;
    v = up ? word(s, WORK) - from : from - word(s, WORK);
    if(time) v = (v / time) << 8 | (v % time << 8) / time;                 /* 24 bits: 16 inteiros, 8 de fracao */
    if(!up) v = -v;
    M(T0) = (uint8_t)v; M(T1) = (uint8_t)(v >> 8); M(T2) = (uint8_t)(v >> 16);
    M(SLIDE_STEP + x) = M(T1); M(SLIDE_STEP + 1 + x) = M(T2); M(SLIDE_LOW + x) = M(T0);
    M(SLIDE + x) = 0; M(SLIDE_REST + x) = 0;
}
/* A nota acabou: le comandos ate a proxima. */
static void voice_next(MgSpc *s, unsigned x){
    uint8_t v; unsigned g = group(x);
    while((v = fetch(s, x)) >= FIRST_COMMAND) if(!song_command(s, x, v)) return;
    if(!M(LENGTH + x)) M(LENGTH + x) = M(LENGTHS + v % 14);
    if(v >= NOTE_REST) return;
    if(v < NOTE_TIE) note_begin(s, x, v / 14);
    v = peek(s, x);
    if(v >= NOTE_TIE && v < NOTE_REST) on(s, HELD + g, BIT);               /* vem uma continuacao: nao desliga */
    else{
        if(v >= NOTE_REST){ slur_off(s, x); legato_off(s, x); }
        flag(s, HELD + g, BIT, (M(SLUR + g) | M(LEGATO + g)) & BIT);
    }
    slide_begin(s, x);
}
static void voice_beat(MgSpc *s, unsigned x){
    SPEND(VOICE);
    M(VOICE) = (uint8_t)x;
    if(!--M(LENGTH + x)) voice_next(s, x);
    else if(M(LENGTH + x) == 2 && !(M(HELD + group(x)) & BIT)){            /* solta um pouco antes da proxima */
        if(x < EFFECTS) off(s, SOUNDING, BIT);
        if(x >= EFFECTS || !(BORROWED & BIT)) on(s, KEY_OFF, BIT);
    }
    voice_ramps(s, x);
}
/* Um tempo: todas as vozes de `bits`, a partir da voz `x`. */
static unsigned beat(MgSpc *s, unsigned x, unsigned first, uint8_t bits){
    SPEND(BEAT);
    BIT = (uint8_t)first;
    for(M(LEFT) = bits; M(LEFT); x += 2, BIT <<= 1){ int due = M(LEFT) & 1; M(LEFT) >>= 1; if(due) voice_beat(s, x); }
    return x;
}

/* ---- pedidos do jogo ---- */
static void voices_cancel(MgSpc *s, uint8_t bits){                         /* corta as vozes de efeitos em `bits` */
    unsigned x;
    M(OCTAVE) = bits; BIT = 0x80;
    for(x = 0x1e; !(BIT & 8); x -= 2, BIT >>= 1){ int c = M(OCTAVE) >> 7; M(OCTAVE) <<= 1; if(c) voice_stop(s, x); }
}
static void stop(MgSpc *s, unsigned what){                                 /* F0 tudo, F1 so a musica, F2 so os efeitos */
    uint8_t bits = (uint8_t)~BORROWED;
    if(!(what & 2)){
        on(s, KEY_OFF, bits); off(s, KEY_ON, bits); off(s, 0x87, bits); off(s, 0x89, bits); off(s, 0x88, bits);
        if(s->heard_song){ s->heard_song = 0; tell(s, MG_SPC_SONG_STOP, M(SONG), 0); }
        M(SONG_VOICES) = M(PAUSED) = M(0x53) = M(0x57) = M(0x55) = M(LEFT) = 0;
        M(KEPT_SONG) = M(SONG) = NO_SONG;
        off(s, MODE, 8);
        if(what & 1) return;
    }
    bits = M(EFFECT_VOICES);
    on(s, KEY_OFF, bits); off(s, KEY_ON, bits); off(s, NEW_VOLUME, bits); off(s, NEW_PITCH, bits);
    voices_cancel(s, bits);
}
/* Efeito $8C, do lado $8D. */
static void effect_start(MgSpc *s){
    unsigned x = 0x1e, at; int part; uint8_t bits;
    SPEND(EFFECT);
    if(word(s, PAUSED)) return;
    at = EFFECT_TABLE + 4u * M(REQUEST + 1); put(s, LOOK, at);
    BIT = 0x80;
    M(OCTAVE) = M(EFFECT_VOICES) ? M(EFFECT_VOICES) : M(SYSTEM_VOICES) ^ 0xf0;
    while(!(M(OCTAVE) & BIT)){ BIT >>= 1; x -= 2; if(BIT & 0x20) break; }  /* no lugar do efeito anterior, se houver */
    M(OCTAVE) = 0;
    for(part = 1; part >= 0; part--){
        unsigned from = word(s, at + 2 * (unsigned)part);
        if(!(from >> 8)) continue;
        put(s, PTR + x, from);
        on(s, OCTAVE, BIT);
        voice_clear(s, x); M(LENGTH + x)++;
        M(VOLUME + 1 + x) = 0x41; M(PAN + 1 + x) = 0x80; M(OCT + x) = 3; M(VOLUME_FADE + x) = M(PAN_FADE + x) = 0;
        voice_stop(s, x); instrument_set(s, x, 4);
        x -= 2; BIT >>= 1;
    }
    bits = M(EFFECT_VOICES) | M(OCTAVE);
    off(s, KEY_ON, bits); off(s, 0x5a, bits); off(s, 0x5c, bits); off(s, 0x60, bits); on(s, KEY_OFF, bits);
    bits = M(OCTAVE); M(BYTE) = M(EFFECT_VOICES);
    BIT = 0x80;
    for(x = 0x1e; !(BIT & 8); x -= 2, BIT >>= 1){ int c = M(BYTE) >> 7; M(BYTE) <<= 1; if(c) voice_stop(s, x); }
    M(EFFECT_VOICES) = bits;
    off(s, 0x87, bits); off(s, 0x89, bits); off(s, 0x88, bits);
    M(SIDE + 1) = M(REQUEST + 2);
    s->heard_effects = 1; tell(s, MG_SPC_EFFECT_START, M(REQUEST + 1), M(SIDE + 1));
}
/* Um dos sons fixos (pedidos 20 a 2F): nao dependem do banco de efeitos e tem o volume cheio. */
static void system_sound(MgSpc *s, uint8_t which){
    unsigned y = (which & 0xfu) << 1, x = 0x20; uint8_t bits = BORROWED & 0xf0;
    if(word(s, PAUSED)) return;
    BIT = 0x80;
    if(bits != 0xf0)                                                       /* a primeira voz livre, ou a de outro som fixo */
        do{ int busy = bits >> 7; x -= 2; bits <<= 1; if(!busy) break; BIT >>= 1; } while(!(BIT & 8));
    else
        do{ x -= 2; if(M(SYSTEM_VOICES) & BIT) break; BIT >>= 1; } while(!(BIT & 8));
    if(!M(SYSTEM_SOUNDS + 1 + y)) return;
    put(s, PTR + x, word(s, SYSTEM_SOUNDS + y));
    voice_clear(s, x); M(LENGTH + x)++;
    voice_stop(s, x);
    bits = BIT;
    off(s, 0x5a, bits); off(s, 0x5c, bits); off(s, 0x60, bits); on(s, KEY_OFF, bits); off(s, KEY_ON, bits);
    off(s, 0x87, bits); off(s, 0x89, bits); off(s, 0x88, bits);
    on(s, SYSTEM_VOICES, bits);
    s->heard_effects = 1; tell(s, MG_SPC_EFFECT_SYSTEM, which & 0xfu, 0);
}
/* Volume da musica (81), dos efeitos (82) ou dos dois (80): em $8C tempos ate $8D. */
static void levels_request(MgSpc *s){
    unsigned x = 0; uint8_t end, a, d, old = M(SONG_LEVEL + 1);
    flag(s, MODE, 8, M(REQUEST) < 0x82 && !M(REQUEST + 2));                /* musica sumindo: o jogo ve isso nas portas */
    if(M(REQUEST) & 1) end = (uint8_t)(M(REQUEST) + 1);
    else if(M(REQUEST) & 2){ end = (uint8_t)(M(REQUEST) + 1); x = 2; }
    else{ end = (uint8_t)(M(REQUEST) + 3); M(REQUEST)++; }
    M(T0) = end;
    for(;; x += 2){
        uint8_t to = M(REQUEST + 2), now = M(SONG_LEVEL + 1 + x);
        a = M(SONG_FADE + x) = M(REQUEST + 1); d = (uint8_t)(to - now);
        if(a && d){ put(s, 0xa9 + x, slope(s, d, to >= now)); M(SONG_LEVEL + x) = 0; }
        else{
            M(SONG_FADE + x) = 0; put(s, SONG_LEVEL + x, (unsigned)to << 8); put(s, 0xa9 + x, 0);
            if(x && now != to) tell(s, MG_SPC_EFFECT_VOLUME, to, 0);
        }
        if(++M(REQUEST) == end) break;
    }
    M(NEW_VOLUME) = 0xff;
    level_tell(s, old);
}
/* O mesmo para um valor so: lado dos efeitos (83), andamento (84) e tom (85). */
static void level_request(MgSpc *s, unsigned fade, unsigned value, unsigned step, int with_sign){
    uint8_t to = M(REQUEST + 2), now = M(value + 1), d; int up = to >= now;
    M(fade) = M(REQUEST + 1); d = (uint8_t)(to - now);
    if(M(fade) && with_sign){ M(BYTE) = now ^ 0x80; d = signed_gap(to, now, &up); }
    if(M(fade) && d){ put(s, step, slope(s, d, up)); M(value) = 0; }
    else{ M(fade) = 0; put(s, value, (unsigned)to << 8); put(s, step, 0); }
}
static Outcome pause_request(MgSpc *s){
    unsigned y;
    if(M(REQUEST + 1)){
        for(y = 5; y < 0x80; y += 0x10){ uint8_t v = chip_read(s, y); out(s, CHIP, v & 0x7f); }
        for(y = 0; y < 0x80; y += 0x10){ chip(s, y, 0); chip(s, y + 1, 0); }
        M(T0) = M(SONG_VOICES); M(T1) = M(EFFECT_VOICES);
        if(word(s, T0)){ put(s, PAUSED, word(s, T0)); M(SONG_VOICES) = M(EFFECT_VOICES) = M(NEW_VOLUME) = 0; tell(s, MG_SPC_PAUSE, 1, 0); }
        M(KEY_ON) = 0;
        for(y = 0x10; y; y--) M(FADE_COUNT + y) = 0;
        return RESTART;
    }
    for(y = 5; y < 0x80; y += 0x10){ uint8_t v = chip_read(s, y); out(s, CHIP, v | 0x80); }
    if(word(s, PAUSED)){
        M(NEW_VOLUME) = 0xff; M(SONG_VOICES) = M(PAUSED); M(EFFECT_VOICES) = M(PAUSED + 1); put(s, PAUSED, 0);
        tell(s, MG_SPC_PAUSE, 0, 0);
    }
    return DONE;
}
/* Medidor de volume das oito vozes, em tres bits cada, para quem quiser desenha-lo. */
static void meters_out(MgSpc *s){
    unsigned side = M(MODE2) & 0x10, from = side ? LEVELS + 8 : LEVELS, to = T0; uint8_t reg = side ? 0x49 : 0x09;
    SPEND(METERS);
    M(OCTAVE) = side ? 0x80 : 0; M(LEFT) = (uint8_t)(from + 8);
    for(; from < M(LEFT); from += 2, reg += 0x10, to++){
        uint8_t wave = chip_read(s, reg);
        M(T4) = high(M(from) << 1 & 0xff, wave) & 0x70;
        M(to) = (swap(high(M(from + 1) << 1 & 0xff, wave)) & 7) | M(T4) | M(OCTAVE);
    }
    BIT = reg; M(0x9e) = (uint8_t)from; M(0x9d) = (uint8_t)to;
    out(s, PORT0, M(T0)); out(s, PORT1, M(T1)); out(s, PORT2, M(T2)); out(s, PORT3, M(T3));
    M(MODE2) ^= 0x10;
}

/* ---- esperas ---- */
static Outcome wait_for(MgSpc *s, unsigned what){ s->wait = (uint8_t)what; return BLOCKED; }
static void clock_wait(MgSpc *s, unsigned what){ out(s, CONTROL, 5); in(s, TICKS1); out(s, CONTROL, 7); s->count = 0; s->wait = (uint8_t)what; }
/* Muda o tamanho do eco: cala a escrita dele, espera o atual terminar e depois o novo. */
static Outcome echo_size(MgSpc *s){
    uint8_t size = M(REQUEST + 1) &= 0xf;
    M(0x80) = size;
    chip(s, DSP_FLAGS, chip_read(s, DSP_FLAGS) | 0x20);
    M(0x81) = chip_read(s, DSP_ECHO_SIZE) & 0xf;
    chip(s, DSP_ECHO_SIZE, size);
    chip(s, DSP_ECHO_AT, 0xf5u - 8u * size);
    clock_wait(s, WAIT_ECHO_OLD);
    return BLOCKED;
}
static int clock_done(MgSpc *s, uint8_t goal){ if(!in(s, TICKS1)) return 0; return ++s->count == goal; }
static void echo_done(MgSpc *s){
    chip(s, DSP_FLAGS, chip_read(s, DSP_FLAGS) & 0xdf);
    if(!M(SONG_VOICES)) M(ECHO_VOLUME + 1) = 0;
    s->wait = WAIT_NONE;
}
static void ports_clear(MgSpc *s){ out(s, CONTROL, 0x17); out(s, CONTROL, 7); }
/* O programa que vem gravado no processador: recebe blocos e comeca no endereco pedido. */
static void loader_begin(MgSpc *s){ out(s, PORT0, 0xaa); out(s, PORT1, 0xbb); s->wait = WAIT_LOADER; }

/* ---- receber dados ---- */
/* Tudo vem em blocos: a CPU muda a porta 0, o som guarda o que esta nas outras e repete o numero. */
static int block_header(MgSpc *s){                                         /* 0: nao ha mais blocos */
    uint8_t kind = in(s, PORT1), number = s->last;
    if(kind == 0xf0){ out(s, PORT0, number); ports_clear(s); s->wait = WAIT_NONE; return 0; }
    out(s, PORT1, kind);
    M(LOOK) = in(s, PORT2); M(LOOK + 1) = in(s, PORT3);
    s->kind = M(LOOK + 1) < 0x1a || M(LOOK + 1) >= 0xf5 ? 0 : kind & 7;    /* fora da area livre: joga fora */
    out(s, PORT0, number);
    s->wait = WAIT_FIRST;
    return 1;
}
static void block_take(MgSpc *s){
    unsigned at = word(s, LOOK);
    if(s->kind >= 1 && s->kind <= 3){
        if(s->kind == 3) M(at++) = in(s, PORT1);
        if(s->kind >= 2) M(at++) = in(s, PORT2);
        M(at++) = in(s, PORT3);
        out(s, PORT0, s->last);
        put(s, LOOK, at);
        if(M(LOOK + 1) == 0xf5) s->kind = 0;
    }else if(s->kind == 7){                                                /* muda de lugar o que ja esta aqui */
        M(DEST) = in(s, PORT2); M(DEST + 1) = in(s, PORT3); out(s, PORT0, s->last);
        s->wait = WAIT_MOVE_SIZE; return;
    }
    s->wait = WAIT_NEXT;
}
static void block_move(MgSpc *s){
    unsigned from = word(s, LOOK), to = word(s, DEST), n, size;
    M(T0) = in(s, PORT2); M(T1) = in(s, PORT3); size = word(s, T0);
    out(s, PORT0, s->last);
    if(!size) size = 0x10000;
    for(n = 0; n < size; n++) M(to + n) = M(from + n);
    M(LOOK + 1) += (uint8_t)(size >> 8); M(DEST + 1) += (uint8_t)(size >> 8);
    put(s, T0, 0);
    s->wait = WAIT_MOVE_FROM;
}

/* ---- comecar uma musica ---- */
static void block_copy(MgSpc *s, unsigned to, unsigned from, unsigned size){ memmove(&M(to), &M(from), size); }
static void song_keep(MgSpc *s){                                           /* guarda a atual, para continuar depois da luta */
    if(M(SONG) == 0x2f) return;
    M(KEPT_SONG) = M(SONG);
    block_copy(s, 0xfa00, 0xf600, 0x400);
    put(s, LOOK, 0xfa00); put(s, DEST, 0xfeff);
    block_copy(s, 0xfe00, 0, 0x80); block_copy(s, 0xff00, 0x100, 0xa0);
}
static void song_back(MgSpc *s){
    M(KEPT_SONG) = NO_SONG;
    block_copy(s, 0xf600, 0xfa00, 0x400);
    put(s, LOOK, 0xfa00); put(s, DEST, 0xfeff);
    block_copy(s, 0, 0xfe00, 0x80); block_copy(s, 0x100, 0xff00, 0xa0);
    M(REQUEST) = 0x81; M(REQUEST + 1) = 0x10; M(REQUEST + 2) = 0xff;       /* e volta subindo o volume */
    M(SONG_LEVEL + 1) = 0x20;
    levels_request(s);
}
static Outcome song_request(MgSpc *s, int keep, uint8_t tracks){
    if(keep) song_keep(s);
    M(SONG_TRACKS) = tracks;                                               /* 10: as vozes do jogo comum; 20: outra lista de inicios */
    chip(s, DSP_KEY_OFF, 0xff);
    M(SONG) = M(REQUEST + 1); M(SONG_LEVEL + 1) = M(REQUEST + 2); M(SONG_FADE) = 0;
    s->after = AFTER_SONG;
    return wait_for(s, WAIT_BLOCK);
}
/* Os dados chegaram: comeca, ou retoma a guardada. */
static void song_begin(MgSpc *s){
    static const uint8_t zero[] = { SONG_VOICES, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, KEY_ON, KEY_OFF, SOUNDING, HELD, SLUR, LEGATO, OWN_VOLUME };
    unsigned x, i, y, from, start; int back = 0;
    put(s, EFFECT_VOICES, 0); off(s, MODE2, 0x20); off(s, MODE, 8); put(s, PAUSED, 0); M(JUMPS) = 0;
    if(M(KEPT_SONG) == M(SONG)){
        song_back(s);
        if(M(SONG_VOICES)){
            M(0x8a) = (M(0x8a) & 0xe0) | M(NOISE_RATE);
            for(x = 0, BIT = 1; BIT; x += 2, BIT <<= 1){
                M(LENGTH + x)++; M(VOICE) = (uint8_t)x;
                instrument_out(s, x);
                chip(s, x << 3, 0); chip(s, x << 3 | 1, 0);
                M(T1) = (uint8_t)(x << 3 | 2); pitch_out(s, x);
            }
            M(0x54) = M(0x56) = M(0x58) = 0; M(KEY_ON) = M(SOUNDING); M(KEY_OFF) = 0;
            back = 1;
        }
    }
    if(!back){
        for(i = 0; i < sizeof zero; i++) M(zero[i]) = 0;
        M(TEMPO + 1) = 1; M(TEMPO_COUNT) = 0xff; M(SONG_VOLUME) = 0xff; M(MARK) = 0;
        for(i = 0; i < 0x10; i++) M(PTR + i) = M(SONG_DATA + 0x04 + ((M(SONG_TRACKS) - 0x10 + i) & 0xff));
        put(s, 0, SONG_DATA + 0x24 - word(s, SONG_DATA));                  /* o que somar aos enderecos da musica */
        start = word(s, SONG_DATA + 2); put(s, T0, start);
        for(x = 0x10, BIT = 0x80; BIT; BIT >>= 1){
            x -= 2; from = word(s, PTR + x);
            if(from == start) continue;                                    /* voz sem uso */
            on(s, SONG_VOICES, BIT); put(s, PTR + x, from + word(s, 0)); voice_clear(s, x);
        }
    }
    for(y = 0; y < 3; y++) M(0x87 + y) = M(0x53 + 2 * y);
    put(s, NEW_VOLUME, 0);
    in(s, TICKS0);
    s->heard_song = 1; tell(s, back ? MG_SPC_SONG_RESUME : MG_SPC_SONG_START, M(SONG), M(SONG_LEVEL + 1));
}

/* ---- atender o jogo ---- */
static Outcome special_request(MgSpc *s, uint8_t what){
    switch(what){
    case 0x80: case 0x81: case 0x82: levels_request(s); break;
    case 0x83: level_request(s, SIDE_FADE, SIDE, 0xb3, 0); M(NEW_VOLUME) = 0xff; if(!M(SIDE_FADE)) tell(s, MG_SPC_EFFECT_SIDE, M(SIDE + 1), 0); break;
    case 0x84: level_request(s, SPEED_FADE, SPEED, 0xb8, 1); M(NEW_PITCH) = 0xff; break;
    case 0x85: level_request(s, TUNE_FADE, TUNE, 0xbd, 1); M(NEW_PITCH) = 0xff; break;
    case 0x89: M(JUMPS) = M(SONG_VOICES); out(s, PORT2, M(SONG_VOICES)); break;   /* deixa a musica seguir para o trecho seguinte */
    case 0xf0: case 0xf1: case 0xf2: stop(s, what); break;
    case 0xf3: flag(s, MODE, 1, M(REQUEST + 1)); M(NEW_VOLUME) = 0xff; break;     /* mono */
    case 0xf4: M(MUTED) = M(REQUEST + 1); M(NEW_VOLUME) = 0xff; break;
    case 0xf5: return pause_request(s);
    case 0xf6:                                                             /* depressa: a musica anda 39 vezes mais rapido */
        flag(s, MODE2, 0x20, M(REQUEST + 1));
        out(s, CONTROL, 6); out(s, PERIOD0, M(REQUEST + 1) ? 0x01 : 0x27); out(s, CONTROL, 7); break;
    case 0xfc: return echo_size(s);
    case 0xfd: chip(s, M(REQUEST + 1), M(REQUEST + 2)); break;
    case 0xfe: return wait_for(s, WAIT_BLOCK);
    case 0xff:
        if(M(REQUEST + 1) == 1) flag(s, MODE2, 0x80, M(REQUEST + 2));
        else if(M(REQUEST + 1) == 2) flag(s, MODE2, 0x40, M(REQUEST + 2));
        else if(M(REQUEST + 1) == 0xf0){ chip(s, DSP_FLAGS, 0xe0); out(s, CONTROL, 0x80); loader_begin(s); return BLOCKED; }
        break;
    default: break;
    }
    return DONE;
}
static Outcome request(MgSpc *s, unsigned after){
    uint8_t what = in(s, PORT0);
    if(!what) return DONE;
    SPEND(REQUEST);
    M(REQUEST + 2) = in(s, PORT2); M(REQUEST + 3) = in(s, PORT3); M(REQUEST) = what; M(REQUEST + 1) = in(s, PORT1);
    ports_clear(s); out(s, PORT0, what);
    s->after = (uint8_t)after;
    if(what >= 0xf0 || (what >= 0x80 && what < 0x90)) return special_request(s, what);
    switch(what){
    case 0x10: return song_request(s, 0, 0x10);
    case 0x11: return song_request(s, 0, 0x20);
    case 0x14: return song_request(s, 1, 0x10);
    case 0x15: return song_request(s, 1, 0x20);
    case 0x18: effect_start(s); return DONE;
    default: if(what >= 0x20 && what < 0x30) system_sound(s, what); return DONE;
    }
}

/* ---- o relogio ---- */
static void step_middle(MgSpc *s){                                         /* os efeitos tem andamento proprio, fixo */
    unsigned sum = 0x78 + M(EFFECT_COUNT);
    M(EFFECT_COUNT) = (uint8_t)sum;
    if(sum > 0xff) beat(s, 0x18, 0x10, swap(BORROWED));
}
static void step_end(MgSpc *s){
    unsigned x = 0;
    BIT = 1;
    for(M(LEFT) = (uint8_t)~BORROWED & M(SONG_VOICES) & M(SOUNDING); M(LEFT); x += 2, BIT <<= 1){
        int due = M(LEFT) & 1; M(LEFT) >>= 1;
        if(due){ M(VOICE) = (uint8_t)x; voice_step(s, x); }
    }
    x = 0x1e; BIT = 0x80;
    for(M(LEFT) = BORROWED; M(LEFT); x -= 2, BIT >>= 1){
        int due = M(LEFT) >> 7; M(LEFT) <<= 1;
        if(due){ M(VOICE) = (uint8_t)x; voice_step(s, x); }
    }
}
static void step_close(MgSpc *s){ put(s, NEW_VOLUME, 0); }
static unsigned tempo_now(const MgSpc *s){                                 /* o da musica, mais ou menos o que o jogo pediu */
    unsigned tempo = M(TEMPO + 1), by = M(SPEED + 1), v;
    if(!by) return tempo;
    v = high(tempo, by);
    if(by & 0x80) return v ? v : 1;
    v = (v << 1 & 0xff) + tempo;
    return v > 0xff ? 0xff : v;
}
static void step(MgSpc *s){                                                /* a cada 39/8 de milissegundo */
    unsigned y, sum; int beaten = 1;
    SPEND(STEP);
    for(y = M(MODE) & 4 || M(MODE2) & 0x40 ? 5 : 17; y; y--){ SPEND(REGS); chip(s, M(CHIP_REGS + y), M(M(CHIP_FROM + y))); }
    M(KEY_OFF) = M(KEY_ON) = 0;
    if(M(MODE2) & 0x80) meters_out(s);
    else{ out(s, PORT2, M(JUMPS)); out(s, PORT3, M(MODE) & 8 ? M(SONG_FADE) : M(SONG_VOICES)); out(s, PORT0, 0); out(s, PORT1, M(MARK)); }
    if(word(s, PAUSED)){ step_close(s); return; }
    if(!--M(FADE_COUNT)){ M(FADE_COUNT) = 7; game_ramps(s); }
    if(!(M(MODE2) & 0x20)){ sum = tempo_now(s) + M(TEMPO_COUNT); M(TEMPO_COUNT) = (uint8_t)sum; beaten = sum > 0xff; }
    if(beaten){
        beat(s, 0, 1, M(SONG_VOICES));
        song_ramps(s);
        switch(request(s, AFTER_MIDDLE)){ case BLOCKED: case RESTART: return; case DONE: break; }
    }
    step_middle(s); step_end(s); step_close(s);
}
static void boot_end(MgSpc *s){
    chip(s, 0x0c, 0x3f); chip(s, 0x1c, 0x3f);
    M(KEY_OFF)--; M(FADE_COUNT) = 7; M(EFFECT_LEVEL + 1)--;
}
static void wait_over(MgSpc *s){                                           /* retoma de onde parou */
    unsigned after = s->after;
    s->after = AFTER_MAIN;
    if(after == AFTER_BOOT) boot_end(s);
    else if(after == AFTER_SONG) song_begin(s);
    else if(after == AFTER_MIDDLE){ step_middle(s); step_end(s); step_close(s); }
}
/* Avanca a espera em curso; 0 se ainda nao ha o que fazer. */
static int wait_step(MgSpc *s){
    uint8_t v, wait = s->wait;
    if(wait == WAIT_ECHO_OLD){
        if(!clock_done(s, M(0x81))) return 0;
        if(M(0x80)) clock_wait(s, WAIT_ECHO_NEW); else echo_done(s);
    }else if(wait == WAIT_ECHO_NEW){
        if(!clock_done(s, M(0x80))) return 0;
        echo_done(s);
    }else{
        v = in(s, PORT0);
        switch(wait){
        case WAIT_LOADER: if(v != 0xcc) return 0; goto loader_block;
        case WAIT_LOADER_FIRST: if(v) return 0; s->wait = WAIT_LOADER_NEXT; s->last = 0; return 1;
        case WAIT_LOADER_NEXT:
            if(v == s->last){ M(s->at) = in(s, PORT1); s->at++; out(s, PORT0, s->last++); return 1; }
            if((int8_t)(s->last - v) >= 0) return 0;
        loader_block:
            s->at = (uint16_t)(in(s, PORT2) | in(s, PORT3) << 8);
            s->wait = in(s, PORT1) ? WAIT_LOADER_FIRST : WAIT_NONE;
            out(s, PORT0, v);
            if(!s->wait) mg_spc_boot(s);
            return 1;
        case WAIT_BLOCK: if(!v) return 0; s->last = v; block_header(s); break;
        default:
            if(v == s->last) return 0;
            s->last = v;
            if(wait == WAIT_FIRST){ block_take(s); return 1; }
            if(v == 0xf0 || (v == 0xff && in(s, PORT1) == 0xf0)){          /* fim do bloco, ou pedido para desligar */
                if(v == 0xff){ M(REQUEST + 1) = 0xf0; special_request(s, 0xff); return 1; }
                if(wait == WAIT_NEXT || wait == WAIT_MOVE_FROM){ block_header(s); break; }
            }
            if(wait == WAIT_MOVE_SIZE) block_move(s);
            else if(wait == WAIT_MOVE_FROM){ M(LOOK) = in(s, PORT2); M(LOOK + 1) = in(s, PORT3); out(s, PORT0, v); s->wait = WAIT_MOVE_TO; }
            else block_take(s);
        }
    }
    if(!s->wait) wait_over(s);
    return 1;
}
static void ends_tell(MgSpc *s){
    if(word(s, PAUSED)) return;
    if(s->heard_song && !M(SONG_VOICES)){ s->heard_song = 0; tell(s, MG_SPC_SONG_END, M(SONG), 0); }
    if(s->heard_effects && !BORROWED){ s->heard_effects = 0; tell(s, MG_SPC_EFFECT_END, 0, 0); }
}

/* ---- para fora ---- */
void mg_spc_power(MgSpc *s){ s->after = AFTER_MAIN; s->heard_song = s->heard_effects = 0; loader_begin(s); }
void mg_spc_boot(MgSpc *s){
    static const uint8_t quiet[] = { 0x0c, 0x1c, 0x2c, 0x3c, 0x2d, 0x3d, 0x4d };
    unsigned i;
    memset(s->m, 0, 0xf0); put(s, KEPT_SONG, 0xffff);
    for(i = 0; i < sizeof quiet; i++) chip(s, quiet[i], 0);
    chip(s, 0x5d, 0x1b);                                                   /* onde esta a lista de instrumentos */
    for(i = 7; i < 0x80; i += 0x10) chip(s, i, 0xa0);
    out(s, CONTROL, 0x30); out(s, PERIOD0, 0x27); out(s, PERIOD1, 0x80); out(s, PERIOD2, 5); out(s, CONTROL, 7);
    M(REQUEST + 1) = 5;
    s->heard_song = s->heard_effects = 0; s->after = AFTER_BOOT;
    echo_size(s);
}
void mg_spc_adopt(MgSpc *s){
    s->wait = WAIT_NONE; s->after = AFTER_MAIN;
    s->heard_song = M(SONG_VOICES) != 0; s->heard_effects = BORROWED != 0;
}
unsigned mg_spc_run(MgSpc *s){
    s->spent = 0;
    while(s->wait) if(!wait_step(s)){ ends_tell(s); return s->spent; }
    if(request(s, AFTER_MAIN) == DONE && in(s, TICKS0)) step(s);
    ends_tell(s);
    return s->spent;
}
int mg_spc_place(MgSpc *s, MgSpcPlace *to){
    /* quem chamou quem, enquanto o eco muda de tamanho */
    static const uint16_t from[][3] = { [AFTER_MAIN] = { 0x0275, 0, 0 }, [AFTER_MIDDLE] = { 0x02c2, 0x037d, 0 }, [AFTER_BOOT] = { 0x025f, 0, 0 } };
    unsigned i, at = 0x1ff; int fresh = s->wait == WAIT_ECHO_NEW; uint16_t calls[4] = { 0, 0, 0, 0 }, n = 0;
    to->pc = 0x0272; to->sp = 0xff; to->a = to->x = 0;
    if(!s->wait) return 1;
    if((!fresh && s->wait != WAIT_ECHO_OLD) || s->after == AFTER_SONG) return 0;
    for(i = 0; from[s->after][i]; i++) calls[n++] = from[s->after][i];
    calls[n++] = fresh ? 0x100e : 0x100b; calls[n++] = fresh ? 0x104a : 0x1040;
    for(i = 0; i < n; i++){ M(at) = (uint8_t)(calls[i] >> 8); M(at - 1) = (uint8_t)calls[i]; at -= 2; }
    to->pc = 0x0ff9; to->sp = (uint8_t)at; to->a = s->count; to->x = fresh ? 0x80 : 0x81;
    return 1;
}
int mg_spc_idle(const MgSpc *s){ return !s->wait; }
void mg_spc_mute(MgSpc *s, int song, int effects, int system){
    s->mute_song = song != 0; s->mute_effects = effects != 0; s->mute_system = system != 0;
    if(!s->wait) M(NEW_VOLUME) = 0xff;
}
MgSpcNow mg_spc_now(const MgSpc *s){
    MgSpcNow n = { -1, M(SONG_LEVEL + 1), M(EFFECT_LEVEL + 1), M(SIDE + 1), word(s, PAUSED) != 0 };
    if((M(SONG_VOICES) || M(PAUSED)) && M(SONG) != NO_SONG) n.song = M(SONG);
    return n;
}
