/* Envio de musicas e pedidos ao processador de som (C5:0000 a 06B9). Cada envio
 * poe os dados em $2141 a $2143 e um numero em $2140, e espera o mesmo numero de
 * volta. As variaveis ficam na pagina $1300:
 *   $00-$03 pedido; $04-$07 musica em curso; $08-$0B a anterior; $1E numero do
 *   proximo envio; $20 instrumentos carregados, $60 o tamanho e $A0 o lugar de
 *   cada um; $F1 fim da memoria livre. Em $1400, os 16 instrumentos da musica;
 *   em $1420, os que faltam carregar; em $1480, inicio e repeticao de cada um. */
#include "magitek_c5.h"
#include "magitek_hw.h"
#define V(o) w[0x1300 + (o)]
#define BANK 0x050000u
#define PATIENCE 0x400u
#define SETTLE 8u

static unsigned rd16(const uint8_t *p){ return p[0] | (unsigned)p[1] << 8; }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static unsigned table(const uint8_t *rom, unsigned at, unsigned index){ return rd16(rom + BANK + at + (uint16_t)index); }

/* O processador de som responde antes de ler $2141 a $2143. No console a CPU demora a por os proximos dados; aqui e
 * preciso dar esse tempo, senao ele le metade de um envio e metade do outro. */
static void settle(void){ unsigned n; if(mg_hw_sound_live()) for(n = 0; n < SETTLE; n++) mg_hw_sound_port(0); }
/* Poe o numero e espera a resposta. */
static void ring(uint8_t v){ mg_hw_out(0x2140, v); while(mg_hw_sound_live() && mg_hw_sound_port(0) != v); settle(); }
/* O mesmo, mas desiste depois de um tempo. */
static void ring_briefly(uint8_t v){
    unsigned n;
    mg_hw_out(0x2140, v);
    for(n = PATIENCE; n && mg_hw_sound_live() && mg_hw_sound_port(0) != v; n--);
    settle();
}
/* Comeca uma musica. Depois de receber a anterior, o processador de som zera as portas; no console a CPU leva mais
 * tempo que isso para pedir outra. Aqui o pedido pode chegar cedo e se perder: sem resposta, vai de novo inteiro. */
static void ring_song(const uint8_t *w){
    unsigned n;
    do {
        mg_hw_out(0x2142, V(2)); mg_hw_out(0x2141, V(1)); mg_hw_out(0x2140, V(0));
        for(n = PATIENCE; n && mg_hw_sound_live() && mg_hw_sound_port(0) != V(0); n--);
    } while(!n);
    settle();
}
static void next(uint8_t *w){ ring(V(0x1e)); V(0x1e) = (V(0x1e) + 1) & 0x7f; }
static void send_to(uint8_t *w, unsigned at){ mg_hw_out16(0x2142, at); mg_hw_out(0x2141, 2); next(w); }
static void send_word(uint8_t *w, unsigned v){ mg_hw_out16(0x2142, v); next(w); }
static void send_end(void){ mg_hw_out(0x2141, 0xf0); ring_briefly(0xf0); }

/* Leitura corrida dos dados: o endereco fica em $12 (banco) e `at`. */
static uint8_t take(uint8_t *w, const uint8_t *rom, uint16_t *at){
    uint8_t v = rom[((unsigned)(V(0x12) - 0xc0) << 16 | *at) % 0x300000u];
    if(!++*at) V(0x12)++;
    return v;
}
static uint16_t point(uint8_t *w, const uint8_t *rom, unsigned list, unsigned index){
    unsigned at = BANK + list + (uint16_t)(3 * index);
    wr16(&V(0xe2), index); V(0x10) = V(0x11) = 0; V(0x12) = rom[at + 2];
    return (uint16_t)rd16(rom + at);
}
static unsigned take_word(uint8_t *w, const uint8_t *rom, uint16_t *at){ unsigned v = take(w, rom, at); return v | (unsigned)take(w, rom, at) << 8; }

static void room(uint8_t *w, uint8_t echo){ V(0xf0) = echo; V(0xf2) = (uint8_t)(0xf5 - 8 * echo); }   /* o eco ocupa o fim da memoria */

void mg_c5_start(uint8_t *w, const uint8_t *rom){
    unsigned x, i, size, count = 0;
    do mg_hw_out16(0x2140, 0xf0ff); while(mg_hw_sound_live() && (mg_hw_sound_port(0) != 0xaa || mg_hw_sound_port(1) != 0xbb));
    for(x = 0; x < 12; x += 2){                                            /* programa, tabelas e notas: seis blocos */
        const uint8_t *from = rom + BANK + table(rom, 0x10, x);
        mg_hw_out16(0x2142, table(rom, 0x1c, x));
        mg_hw_out(0x2141, x ? (uint8_t)count : 0xcc); ring(x ? (uint8_t)count : 0xcc);
        size = rd16(from);
        for(i = 0; i < size; i++){ mg_hw_out(0x2141, from[2 + i]); ring((uint8_t)i); }
        count = (uint8_t)(size + 3); if(!count) count = 1;
    }
    mg_hw_out16(0x2142, 0x200); mg_hw_out(0x2141, 0); ring((uint8_t)count); mg_hw_out(0x2140, 0);
    for(i = 0; i < 0x100; i++) V(i) = 0;
    V(5) = 0xff;
    size = rd16(rom + BANK + 0x1ec7) + 0x4800;
    wr16(&V(0xf8), size); wr16(&V(0xa0), size);
    V(0xfa) = 0; V(0xfb) = 0xc5; room(w, 5); V(0xf1) = 0;
}
/* As musicas que tocam uma vez so mudam o pedido 10 para 14. */
static void song_kind(uint8_t *w, const uint8_t *rom){
    unsigned i;
    if(V(0) < 0x14)
        for(i = 0; rom[BANK + 0x6f9 + i] != V(1); i++) if(rom[BANK + 0x6f9 + i] & 0x80) return;
    V(0) |= 4;
}
/* Uma musica grande passou por cima dos efeitos: envia-os de novo. */
static void effects_restore(uint8_t *w, const uint8_t *rom){
    unsigned x = 0, size = rd16(rom + BANK + 0x205c);
    do mg_hw_out(0x2140, 0xfe); while(mg_hw_sound_live() && mg_hw_sound_port(0) != 0xfe);
    V(0x1e) = 0x7f; send_to(w, 0x2c00);
    wr16(&V(0x1c), size);
    do { send_word(w, rd16(rom + BANK + 0x205e + x)); x += 2; } while(x != size);
    send_end(); V(0xf3) = 0;
}
/* Copia um instrumento da ROM para o lugar `x`. */
static void sample_send(uint8_t *w, const uint8_t *rom, unsigned x, uint16_t at){
    uint16_t left;
    mg_hw_out16(0x2142, rd16(&V(0xa0 + x))); mg_hw_out(0x2141, 3); next(w);
    left = (uint16_t)take_word(w, rom, &at);
    wr16(&V(0x1c), left); wr16(&V(0x60 + x), left); wr16(&V(0xa2 + x), rd16(&V(0xa0 + x)) + left);
    do {
        mg_hw_out(0x2141, take(w, rom, &at)); mg_hw_out(0x2142, take(w, rom, &at)); mg_hw_out(0x2143, take(w, rom, &at));
        next(w); left = (uint16_t)(left - 3);
    } while(left);
    V(0x1e) = 0xf0;
}
static void samples_send(uint8_t *w, const uint8_t *rom){
    unsigned x = 0, y, i;
    while(x < 0x40 && V(0x20 + x)) x += 2;
    if(x == 0x40) for(x = 0, i = 0; i < 0x40; i++) V(0x20 + i) = 0;
    for(y = 0; y < 0x20 && rd16(w + 0x1420 + y); y += 2, x += 2){
        uint16_t at; unsigned id = rd16(w + 0x1420 + y);
        wr16(&V(0x20 + x), id); at = point(w, rom, 0x3c5f, id - 1); sample_send(w, rom, x, at);
    }
}
/* Tira os instrumentos sem uso e junta os que ficam. */
static void samples_pack(uint8_t *w){
    unsigned x, y, i;
    mg_hw_out(0x2141, 7);
    for(x = 0; x < 0x40 && rd16(&V(0x20 + x)); x += 2){
        for(i = 0; i < 0x20 && rd16(w + 0x1400 + i) != rd16(&V(0x20 + x)); i += 2);
        if(i == 0x20) wr16(&V(0x20 + x), 0);
    }
    for(x = 0; x < 0x40 && rd16(&V(0x20 + x)); x += 2);
    wr16(&V(0x1c), x);
    for(i = 0x40; i && !rd16(&V(0x1e + i)); i -= 2);
    if(i == x) return;                                                     /* nenhum buraco no meio */
    for(y = 0; y < 0x40; y += 2){
        if(rd16(&V(0x20 + y))) continue;
        for(x = y + 2; x < 0x40 && !rd16(&V(0x20 + x)); x += 2);
        if(x >= 0x40) break;
        wr16(&V(0x20 + y), rd16(&V(0x20 + x))); wr16(&V(0x20 + x), 0);
        send_word(w, rd16(&V(0xa0 + x)));
        send_word(w, rd16(&V(0xa0 + y)));
        wr16(&V(0xa2 + y), rd16(&V(0xa0 + y)) + rd16(&V(0x60 + x)));
        mg_hw_out16(0x2142, rd16(&V(0x60 + x))); wr16(&V(0x60 + y), rd16(&V(0x60 + x))); next(w);
    }
    V(0x1e) = 0xf0;
}
/* Inicio, repeticao, afinacao e volume dos 16 instrumentos, e as notas da musica. */
static void song_send(uint8_t *w, const uint8_t *rom){
    unsigned x, y, i; uint16_t at; int left;
    for(x = 0; x < 0x20; x += 2){
        unsigned id = rd16(w + 0x1400 + x), start = 0, loop = 0;
        for(y = 0; id && y < 0x40 && rd16(&V(0x20 + y)) != id; y += 2);
        if(id && y < 0x40){ start = rd16(&V(0xa0 + y)); loop = start + table(rom, 0x3d1c, 2 * (id - 1)); }
        wr16(w + 0x1480 + 2 * x, start); wr16(w + 0x1482 + 2 * x, loop);
    }
    wr16(&V(0x10), 0x14c0);
    send_to(w, 0x1b80); for(x = 0; x < 0x40; x += 2) send_word(w, rd16(w + 0x1480 + x));
    for(i = 0; i < 2; i++){
        V(0x1e) = 0xf0; send_to(w, i ? 0x1ac0 : 0x1a40);
        for(x = 0; x < 0x20; x += 2) send_word(w, table(rom, i ? 0x3e18 : 0x3d9a, 2 * (rd16(w + 0x1400 + x) - 1)));
    }
    V(0x1e) = 0xf0;
    if(!(V(5) & 0x80)) for(i = 0; i < 4; i++) V(8 + i) = V(4 + i);
    for(i = 0; i < 4; i++) V(4 + i) = V(i);
    send_to(w, 0x1c00);
    at = point(w, rom, 0x3e96, V(1));
    i = take_word(w, rom, &at); wr16(&V(0x1c), i);
    if(i >= 0x1000) V(0xf3)++;
    left = (int16_t)i;
    do { mg_hw_out(0x2142, take(w, rom, &at)); mg_hw_out(0x2143, take(w, rom, &at)); next(w); left -= 2; } while(left >= 0);
    send_end();
}
static void song_play(uint8_t *w, const uint8_t *rom){
    unsigned i, j, need = 0, missing = 0;
    if(V(1) == V(5) || V(1) >= rom[BANK + 0x3c5e]) return;
    song_kind(w, rom);
    if(!(V(1) == 0x54 && V(5) == 0x53) && V(0xf3)) effects_restore(w, rom);
    ring_song(w); V(0x1e) = (V(0) + 1) & 0x7f;
    for(i = 0x141f; i < 0x1440; i++) w[i] = 0;
    for(i = 0; i < 0x20; i += 2){                                          /* quais ainda nao estao na memoria de som */
        unsigned id = table(rom, 0x3f95, V(1) * 0x20u + i);
        wr16(w + 0x1400 + i, id);
        for(j = 0; j < 0x40 && rd16(&V(0x20 + j)) != id; j += 2);
        if(j == 0x40){ wr16(w + 0x1420 + missing, id); missing += 2; }
    }
    wr16(&V(0x10), 0x1420); wr16(&V(0x12), 0x1420 + missing); wr16(&V(0x1c), V(1) * 0x20u + 0x20);
    if(rd16(w + 0x1420)){
        for(i = 0; i < 0x20 && rd16(w + 0x1420 + i); i += 2){ uint16_t at = point(w, rom, 0x3c5f, rd16(w + 0x1420 + i) - 1); need = (need + take_word(w, rom, &at)) & 0xffff; }
        wr16(&V(0x1c), need);
        for(i = 0x40; i && !rd16(&V(0x1e + i)); i -= 2);
        if(i && rd16(&V(0xa0 + i)) + need >= rd16(&V(0xf1))) samples_pack(w);
        samples_send(w, rom);
    }
    song_send(w, rom);
}
/* Pedido repassado como veio: efeito, volume, pausa. */
static void direct(uint8_t *w){
    unsigned i, v = V(0);
    mg_hw_out(0x2143, V(3)); mg_hw_out(0x2142, V(2)); mg_hw_out(0x2141, V(1)); ring_briefly((uint8_t)v);
    if(v == 0xf0 || v == 0xf1){                                            /* silencio: guarda a musica que tocava */
        if(!(V(5) & 0x80)) for(i = 0; i < 4; i++) V(8 + i) = V(4 + i);
        V(5) = 0xff;
    } else if(v == 0xfc){ room(w, V(1) & 15); for(i = 0; i < 0x40; i++) V(0x20 + i) = 0; }
}
void mg_c5_command(uint8_t *w, const uint8_t *rom){
    uint8_t v = V(0);
    if(v >= 0x30 && v < 0x40){                                             /* atalho: a musica do numero */
        unsigned at = BANK + 0x6b9 + 4u * (v & 15), i;
        for(i = 0; i < 4; i++) V(i) = rom[at + i];
        v = V(0);
    }
    if(v >= 0x10 && v < 0x18){ if(!(v & 2)) song_play(w, rom); }
    else if(v >= 0x80 || (v >= 0x18 && v < 0x30)) direct(w);
    V(0) = 0;
}
