/* Batalha na tela (banco C1), primeira parte: contas de apoio, copias para o
 * video, listas de efeito por linha e o que se manda a cada quadro.
 *
 * Cada funcao repete a rotina original, com as mesmas variaveis de trabalho na
 * WRAM. As tabelas sao lidas da ROM; nenhum dado do jogo fica aqui. */
#include <string.h>
#include "magitek_c1.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void add16(uint8_t *to, const uint8_t *from, unsigned v){ wr16(to, rd16(from) + v); }
#define C1(a) (0x10000u + (a))
#define C2(a) (0x20000u + (a))

/* ---- contas ---- */
/* 8 x 8 = 16 bits: $22 * $24 em $26. */
void mg_c1_multiply(uint8_t *w){ wr16(w + 0x26, w[0x22] * w[0x24]); }
/* Soma e desloca, como o original: numero de 8 ou 16 bits vezes outro de 16. */
static void multiply_slow(uint8_t *w, unsigned a, unsigned b, unsigned to, unsigned carry, unsigned bits){
    uint32_t total = 0, piece = rd16(w + b);
    unsigned n = rd16(w + a);
    for(; bits; bits--){
        if(n & 1) total += piece;
        n >>= 1;
        piece <<= 1;
    }
    wr16(w + a, n);
    wr16(w + b, piece);
    wr16(w + carry, piece >> 16);
    wr16(w + to, total);
    wr16(w + to + 2, total >> 16);
}
void mg_c1_multiply_8x16(uint8_t *w){ multiply_slow(w, 0x2c, 0x2e, 0x30, 0x34, 8); }
void mg_c1_multiply_16x16(uint8_t *w){ multiply_slow(w, 0x2c, 0x2e, 0x30, 0x34, 16); }
void mg_c1_multiply_wide(uint8_t *w){                                      /* $22 so perde os bits de baixo: a conta e com 16 bits */
    multiply_slow(w, 0x22, 0x24, 0x26, 0x2a, 8);
}
/* $2C * $2E em $30, girando os bits; o bit que sobra de fora entra em $2E. */
void mg_c1_multiply_turn(uint8_t *w, unsigned carry){
    unsigned i, out, n = w[0x2e], high = 0, low = 0;
    for(i = 0; i < 8; i++){
        out = n & 1;
        n = (n >> 1) | (carry << 7);
        carry = out;
        if(out){ high += w[0x2c]; carry = high >> 8; high &= 0xff; }
        out = high & 1;
        high = (high >> 1) | (carry << 7);
        carry = low & 1;
        low = (low >> 1) | (out << 7);
    }
    w[0x2e] = (uint8_t)n;
    w[0x30] = (uint8_t)low;
    w[0x31] = (uint8_t)high;
}
/* Seno de $16 (512 passos por volta) vezes $24, com sinal. */
unsigned mg_c1_sine(uint8_t *w, const uint8_t *rom){
    unsigned v = rd16(rom + C2(0xfc6d) + (rd16(w + 0x16) & 0x1ff)), minus = v & 0x8000, high;
    if(minus) v ^= 0xffff;
    wr16(w + 0x22, v);
    wr16(w + 0x26, (v & 0xff) * w[0x24]);
    wr16(w + 0x28, 0);
    add16(w + 0x27, w + 0x27, (v >> 8) * w[0x24]);
    high = w[0x27] >> 7;
    wr16(w + 0x26, rd16(w + 0x26) << 1);
    wr16(w + 0x28, (rd16(w + 0x28) << 1) | high);
    v = rd16(w + 0x28);
    return (minus ? 0u - v : v) & 0xffff;
}
unsigned mg_c1_random(uint8_t *w, const uint8_t *rom){ return rom[0xfd00 + w[0x72]++]; }
unsigned mg_c1_bit(const uint8_t *rom, unsigned n){ return rom[C1(0x1a01) + n]; }
/* O menor bit ligado; 0 se nenhum. */
unsigned mg_c1_bit_index(unsigned bits){
    unsigned i;
    for(i = 0; i < 8; i++) if(bits >> i & 1) return i;
    return 0;
}

/* ---- numeros na tela ---- */
/* Apaga ate tres zeros a esquerda; $68 e o desenho do zero. */
void mg_c1_digits_trim(uint8_t *w){
    unsigned i;
    for(i = 0; i < 3 && w[0x69 + i] == w[0x68]; i++) w[0x69 + i] = 0xff;
}
/* Quantas vezes $14 (24 bits) cabe em $10. */
void mg_c1_digit_next(uint8_t *w){
    uint32_t n = rd16(w + 0x10) | (uint32_t)w[0x12] << 16, by = rd16(w + 0x14) | (uint32_t)w[0x16] << 16;
    w[0x18] = 0;
    for(; n >= by; n -= by) w[0x18]++;
    wr16(w + 0x10, n);
    w[0x12] = (uint8_t)(n >> 16);
}
/* $10 (24 bits) em oito algarismos. */
void mg_c1_digits_8(uint8_t *w, const uint8_t *rom){
    unsigned i;
    memset(w + 0x69, 0, 8);
    for(i = 0; i < 7; i++){
        memcpy(w + 0x14, rom + C1(0x1aa3) + 4 * i, 3);
        mg_c1_digit_next(w);
        w[0x69 + i] = (uint8_t)(w[0x18] + w[0x68]);
    }
    w[0x70] = (uint8_t)(w[0x10] + w[0x68]);
}
void mg_c1_digits_4(uint8_t *w, unsigned n){
    unsigned i;
    wr16(w + 0x22, n / 1000);
    wr16(w + 0x24, n / 100 % 10);
    wr16(w + 0x26, n / 10 % 10);
    wr16(w + 0x28, n % 10);
    for(i = 0; i < 4; i++) w[0x69 + i] = (uint8_t)(w[0x22 + 2 * i] + w[0x68]);
}

/* ---- video ---- */
static void send(unsigned bank, unsigned from, unsigned size){
    mg_hw_out16(0x4372, from);
    mg_hw_out(0x4374, (uint8_t)bank);
    mg_hw_out16(0x4375, size);
    mg_hw_out(0x420b, 0x80);
}
/* $36 bytes para o video. */
void mg_c1_video_send(uint8_t *w, unsigned bank, unsigned from, unsigned to){
    mg_hw_out16(0x2116, to);
    mg_hw_out16(0x4372, from);
    mg_hw_out(0x4374, (uint8_t)bank);
    mg_hw_out(0x4370, 1);
    mg_hw_out(0x4371, 0x18);
    mg_hw_out16(0x4375, rd16(w + 0x36));
    mg_hw_out(0x420b, 0x80);
}
/* 16 pedacos de uma linha de mapa, a partir de $36. */
void mg_c1_video_send_column(uint8_t *w, unsigned bank, unsigned from){
    unsigned at = rd16(w + 0x36), i;
    mg_hw_out16(0x4372, from);
    mg_hw_out(0x4374, (uint8_t)bank);
    mg_hw_out(0x4370, 1);
    mg_hw_out(0x4371, 0x18);
    for(i = 0; i < 16; i++, at += 0x20){
        mg_hw_out16(0x2116, at);
        mg_hw_out(0x4375, 0x20);
        mg_hw_out(0x420b, 0x80);
    }
    wr16(w + 0x38, 0);
}
static void video_fill(unsigned at, unsigned count, unsigned value){
    mg_hw_out16(0x2116, at);
    do mg_hw_out16(0x2118, value); while((count = (count - 1) & 0xffff) != 0);
}
void mg_c1_video_blank(unsigned at, unsigned count){ video_fill(at, count, 0x01ee); }
/* As tres casas vazias: atras de tudo, a do fundo e a normal; $10 fica com a escolhida. */
void mg_c1_video_fill(uint8_t *w, unsigned at, unsigned count, uint8_t kind){
    wr16(w + 0x10, kind == 0 ? 0xee : kind == 1 ? 0x2ee : 0x1ee);
    video_fill(at, count, rd16(w + 0x10));
}
void mg_c1_video_fill_with(uint8_t *w, unsigned at, unsigned count){ video_fill(at, count, rd16(w + 0x10)); }
void mg_c1_video_clear(unsigned at, unsigned size){
    mg_hw_out16(0x2116, at);
    mg_hw_out16(0x4375, size);
    mg_hw_out16(0x4372, 0x196d);
    mg_hw_out(0x4370, 9);
    mg_hw_out(0x4371, 0x18);
    mg_hw_out(0x4374, 0xc1);
    mg_hw_out(0x420b, 0x80);
}
/* A copia pedida em $8000, se houver. */
void mg_c1_video_queue(uint8_t *w){
    if(!w[0x8000]) return;
    memmove(w + 0x36, w + 0x8006, 2);
    mg_c1_video_send(w, w[0x8003], rd16(w + 0x8001), rd16(w + 0x8004));
    w[0x8000] = 0;
}

/* ---- som ---- */
void mg_c1_sound_turn(uint8_t *w){ mg_hw_out(0x2140, 0x22); w[0x95] = 0; }
void mg_c1_sound_no(uint8_t *w){ mg_hw_out(0x2140, 0x21); w[0x94] = 0; }
void mg_c1_sound_move(uint8_t *w){ mg_hw_out(0x2140, 0x20); w[0x96] = 0; }
void mg_c1_sound_ready(uint8_t *w){
    mg_hw_out(0x2140, (uint8_t)(w[0x6198 + (w[0x62ca] & 3)] + 0x28));
    w[0x93] = 0;
}
void mg_c1_sound_ask(uint8_t *w, uint8_t effect){
    w[0xe9e9] = effect;
    w[0xe9ea] = w[0x10];
    w[0xe9e8] = 0x18;
    w[0xe9ec]++;
}
/* Um som por quadro, o mais importante primeiro. */
void mg_c1_sound_step(uint8_t *w){
    if(w[0xe9ed]) return;
    if(w[0xe9ec]){
        mg_hw_out(0x2142, w[0xe9ea]);
        mg_hw_out(0x2141, w[0xe9e9]);
        mg_hw_out(0x2140, w[0xe9e8]);
        w[0xe9ec] = 0;
    }else if(w[0x6281]){ mg_hw_out(0x2140, 0x2c); w[0x6281] = 0; }
    else if(w[0x93]) mg_c1_sound_ready(w);
    else if(w[0x94]) mg_c1_sound_no(w);
    else if(w[0x95]) mg_c1_sound_turn(w);
    else if(w[0x96]) mg_c1_sound_move(w);
    else if(w[0x97]){ mg_hw_out(0x2140, 0x89); w[0x97] = 0; }
}
/* L e R ou pausa da musica: 1 enquanto o pedido ocupa o som. */
unsigned mg_c1_sound_pause(uint8_t *w){
    if(w[0x62ab]){
        if(w[0xe9ed] || w[0x09] != 0x10) return 1;
        w[0x62ab] = 0;
    }else{
        if(w[0x628a] || w[0xe9ed] || w[0xec0f] || w[0x09] != 0x10) return 0;
        w[0x62ab] = 1;
    }
    mg_hw_out(0x2141, w[0x62ab]);
    mg_hw_out(0x2140, 0xf5);
    return 1;
}

/* ---- quem esta pronto para agir ---- */
unsigned mg_c1_ready_first(uint8_t *w){ return w[0x4001 + (w[0x10] & 3)]; }
void mg_c1_colors_keep(uint8_t *w){ memmove(w + 0xebff, w + 0x200d, 16); }
/* Troca o numero $10 por $12 na fila; 1 se achou. */
unsigned mg_c1_ready_rename(uint8_t *w){
    unsigned i;
    for(i = 0; i < 4; i++) if(w[0x4001 + i] == w[0x10]){ w[0x4001 + i] = w[0x12]; return 1; }
    return 0;
}
/* Tira os buracos da fila. */
void mg_c1_ready_pack(uint8_t *w){
    w[0x10] = w[0x12] = 0;
    do{
        if(mg_c1_ready_rename(w)) w[0x12]++;
        w[0x10]++;
    }while(w[0x10] != 5);
    for(w[0x10] = w[0x12]; w[0x10] != 5; w[0x10]++){
        w[0x12] = 0xff;
        mg_c1_ready_rename(w);
    }
}

/* ---- listas por linha (HDMA) ---- */
static void line_channel(unsigned channel, const uint8_t *from){
    unsigned i;
    for(i = 0; i < 5; i++) mg_hw_out((uint16_t)(0x4300 + 16 * channel + i), from[i]);
}
void mg_c1_lines_window(uint8_t *w, const uint8_t *rom){
    if(w[0x7b95]){
        line_channel(3, rom + C2(0xd368) + (w[0x7b95] == 1 ? 0x23 : 0x0f));
        w[0x7b95] = 0;
        mg_hw_out(0x4337, 0x7e);
    }
    if(w[0x7b96]){
        w[0x7b96] = 0;
        line_channel(5, rom + C2(0xd39a));
        mg_hw_out(0x4357, 0x7e);
    }
}
void mg_c1_lines_color(uint8_t *w, const uint8_t *rom){
    line_channel(7, rom + C2(0xd395));
    mg_hw_out(0x4377, 0x7e);
    w[0x7bef] |= 0x80;
}
void mg_c1_lines_light(uint8_t *w, const uint8_t *rom){
    if(!w[0x7b97]) return;
    line_channel(6, rom + C2(0xd368) + (w[0x7b97] == 1 ? 0x28 : 0x1e));
    w[0x7b97] = 0;
    mg_hw_out(0x4367, 0x7e);
}
/* Qual lista cada camada usa; o bit 80 diz que ja foi mandada. */
void mg_c1_lines_choose(uint8_t *w, const uint8_t *rom){
    unsigned i, v;
    for(i = 0; i < 3; i++){
        if(w[0x800c + i] & 0x80) continue;
        v = w[0x800c + i];
        w[0x800c + i] = (uint8_t)(v | 0x80);
        if(i == 2) v = (v + w[0x7b8a]) & 0x7f;
        v = 2 * v & 0xff;
        mg_hw_out((uint16_t)(0x4302 + 16 * i), rom[C2(0xd150) + v]);
        mg_hw_out((uint16_t)(0x4303 + 16 * i), rom[C2(0xd151) + v]);
    }
    mg_hw_out(0x420c, w[0x7bef]);
}
/* Fundos que ondulam o tempo todo. */
void mg_c1_lines_terrain(uint8_t *w){
    if(w[0xecb8] == 0x0f || w[0xecb8] == 0x2c) w[0x800d] = 0x0a;
    else if(w[0xecb8] == 0x2e) w[0x800d] = 0x0b;
}
void mg_c1_lines_setup(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 7; i++) line_channel(i, rom + C2(0xd368) + 5 * i), mg_hw_out((uint16_t)(0x4307 + 16 * i), 0x7e);
    w[0x10] = 0;
    w[0x800c] = 3; w[0x800d] = 4; w[0x800e] = 5;
    mg_c1_lines_choose(w, rom);
    w[0x7bef] = 0x7f;
    mg_c1_lines_terrain(w);
}
void mg_c1_lines_clear(uint8_t *w){
    unsigned i;
    for(i = 0; i < 0x25c; i += 4) wr16(w + 0x43f7 + i, 0xffff);
}

/* ---- por quadro ---- */
/* Janela de texto: um oitavo por quadro. */
void mg_c1_window_send(uint8_t *w, const uint8_t *rom){
    unsigned x;
    if(!w[0x64b8]) return;
    if(!w[0x64b9]) w[0x64b9] = 8;
    x = 2 * (w[0x98] & 7);
    mg_hw_out16(0x2116, rd16(rom + C2(0xd2a4) + x));
    mg_hw_out16(0x4372, rd16(rom + C1(0x0461) + 2 * w[0x64b8]) + rd16(rom + C2(0xd2b4) + x));
    mg_hw_out16(0x4375, 0x40);
    mg_hw_out(0x4374, 0x7e);
    mg_hw_out(0x4370, 1);
    mg_hw_out(0x4371, 0x18);
    mg_hw_out(0x420b, 0x80);
    if(!--w[0x64b9]) w[0x64b8] = 0;
}
void mg_c1_menu_send(uint8_t *w, const uint8_t *rom){
    unsigned x;
    if(!w[0x7bbb]) return;
    w[0x629b]++;
    if(!w[0x62aa]) w[0x62aa] = 8;
    x = 2 * (w[0x98] & 7);
    wr16(w + 0x36, 0x40);
    mg_c1_video_send(w, 0x7e, rd16(w + 0x7bc0) + rd16(rom + C2(0xd2b4) + x), rd16(w + 0x7bbe) + rd16(rom + C2(0xd294) + x));
    if(!--w[0x62aa]) w[0x7bbb] = 0;
}
/* Quantidade do item em uso e nome do comando de quem esta na vez. */
void mg_c1_count_draw(uint8_t *w, const uint8_t *rom){
    unsigned x, y, n;
    for(x = 0; x < 4 && w[0x64d6 + x] != w[0x62ca]; x++){}
    x = rom[C2(0xd364) + (x & 3)];
    for(y = 0; y < 14; y += 2){
        n = w[0x5ca5 + x + y];
        w[0x5d15 + y] = (uint8_t)(n == 0x15 ? n : n + 0x54);
    }
    n = w[0x6178];
    w[0x40] = (uint8_t)(n / 100);
    w[0x41] = (uint8_t)(n / 10 % 10);
    w[0x5d27] = (uint8_t)(n % 10 + 8);
    w[0x5d28] = w[0x5d26] = w[0x5d24] = 2;
    w[0x5d25] = (uint8_t)(w[0x41] + 8);
    w[0x5d23] = (uint8_t)(w[0x40] + 8);
    if(w[0x5d23] == 8){
        w[0x5d23] = 0xff;
        w[0x5d24] = 0;
    }
    if(!w[0x41]){ w[0x5d25] = 0xff; w[0x5d26] = 0; }                       /* o original apaga a dezena zero mesmo depois de centena */
}
/* As duas camadas de efeito: desenho novo e posicao. */
void mg_c1_effect_layers_send(uint8_t *w, const uint8_t *rom){
    if(w[0x7b15]){
        w[0x7b15] = 0;
        if(!w[0x60a7]){
            wr16(w + 0x36, rd16(rom + C1(0x0591) + (2 * w[0x62c8] & 0xff)));
            w[0x62c8] = 0;
            mg_c1_video_send_column(w, w[0x7b1c], rd16(w + 0x7b1a));
        }
        wr16(w + 0x64b4, rd16(w + 0x7b16) - rd16(w + 0x7b1d));
        wr16(w + 0x64b6, rd16(w + 0x7b18) - rd16(w + 0x7b1f));
    }
    if(w[0x7b21]){
        w[0x7b21] = 0;
        if(!w[0x60a8]){
            unsigned which = w[0x62c9];
            w[0x62c9] = 0;
            wr16(w + 0x36, which == 0 ? 0x5400 : which == 1 ? 0x5410 : which == 2 ? 0x5600 : 0x5610);
            mg_c1_video_send_column(w, w[0x7b28], rd16(w + 0x7b26));
        }
        if((w[0x800e] & 0x7f) == 5){
            wr16(w + 0x4af5, rd16(w + 0x7b22) - rd16(w + 0x7b29));
            wr16(w + 0x4af7, rd16(w + 0x7b24) - rd16(w + 0x7b2b));
        }
    }
}
void mg_c1_tiles_send(uint8_t *w){
    if(!w[0x6316]) return;
    w[0x6316] = 0;
    wr16(w + 0x36, 0x80);
    mg_c1_video_send(w, 0x7e, 0x60b3, rd16(w + 0x6317));
}
/* Onde ficam os cantos e o centro de cada inimigo e aliado, para os cursores. */
void mg_c1_places_update(uint8_t *w){
    unsigned i, x, wide, tall, at;
    w[0x7b6b] = 0;
    for(x = 0; x < 12; x += 2){
        wide = w[0x812f + x];
        tall = w[0x8130 + x];
        wr16(w + 0x800f + x, rd16(w + 0x80c3 + x) + 4 * wide);
        wr16(w + 0x36, 8 * tall);
        wr16(w + 0x801b + x, rd16(w + 0x80cf + x) + 4 * tall);
        wr16(w + 0x8027 + x, rd16(w + 0x80cf + x) + 8 * tall - 8);
        wr16(w + 0x804b + x, rd16(w + 0x8027 + x) + rd16(w + 0x8057 + x));
        wr16(w + 0x8063 + x, rd16(w + 0x80c3 + x) - 8 + rd16(w + 0x807b + x));
        wr16(w + 0x806f + x, rd16(w + 0x80cf + x) + 4 * tall);
    }
    for(i = 0; i < 4; i++){
        at = rd16(w + 0x61b7 + 32 * i) + rd16(w + 0x61c5 + 32 * i) + rd16(w + 0x61d4 + 32 * i);
        wr16(w + 0x36, at);
        wr16(w + 0x8087 + 2 * i, at - 0x10 + rd16(w + 0x809f + 2 * i));
        wr16(w + 0x8033 + 2 * i, at + 8);
        at = ((rd16(w + 0x61b9 + 32 * i) + rd16(w + 0x61c7 + 32 * i)) & 0xffff) + 8;
        wr16(w + 0x8093 + 2 * i, at);
        wr16(w + 0x803b + 2 * i, at);
        wr16(w + 0x8043 + 2 * i, at + 8 + (at >> 16));
    }
    w[0x6193] = w[0x2f47] ^ 0xff;
    at = w[0x201d] & w[0x61ac] & w[0x2f47];
    if(at){                                                                /* o aliado que luta do outro lado vira o alvo de numero 5 */
        x = 2 * mg_c1_bit_index(at);
        wr16(w + 0x806d, rd16(w + 0x8087 + x) + (w[0x201f] == 1 ? 0u - 0x20 : 0x20));
        memmove(w + 0x8079, w + 0x8093 + x, 2);
        memmove(w + 0x8019, w + 0x8033 + x, 2);
        memmove(w + 0x8025, w + 0x803b + x, 2);
        memmove(w + 0x8031, w + 0x8043 + x, 2);
        wr16(w + 0x80cd, rd16(w + 0x8033 + x) - 12);
        wr16(w + 0x80d9, rd16(w + 0x803b + x) - 8);
        wr16(w + 0x8139, 0x32);
        wr16(w + 0x8085, (w[0x201f] & 1) ^ 1);
        w[0x6195] = 0x20;
        w[0x7b79] |= 0x20;
    }else w[0x6195] = 0;
    w[0x92] = (uint8_t)((w[0x201e] & w[0x61ab] & w[0x2f46]) | w[0x6195]);
}
/* Esconde os cursores e numeros. */
void mg_c1_sprites_front_clear(uint8_t *w){
    unsigned x, i;
    memset(w + 0x501, 0, 0x1b);
    w[0x51c] = 0x80;
    for(x = 0; x < 0x34; x += 4) for(i = 0; i < 8; i++) wr16(w + 0x320 + 0x34 * i + x, 0xe0e0);
    for(i = 0; i < 3; i++) wr16(w + 0x4c0 + 4 * i, 0xe0e0);
}
/* Posicao das camadas linha a linha, somada ao tremor e a onda da vez. */
void mg_c1_lines_scroll(uint8_t *w){
    unsigned x, i, mode, wave, many, across, down;
    wr16(w + 0x44, w[0x6283]);
    if(rd16(w + 0x6197)){
        wr16(w + 0x6197, 0);
        for(x = 0; x < 0x98; x += 4) for(i = 0; i < 4; i++) memmove(w + 0x9f21 + 0x98 * i + x, w + 0x9a21 + 0x98 * i + x, 2);
    }
    mode = w[0x800c] & 0x7f;
    wr16(w + 0x34, mode == 6 ? 1 : mode == 8 ? 0x8000 : 0);
    memmove(w + 0x36, w + 0x64b0, 4);
    if(mode){
        if(w[0x62a9]) memmove(w + 0x3a, w + 0x64b0, 4);
        else{ memmove(w + 0x3a, w + 0x64b4, 2); wr16(w + 0x3c, rd16(w + 0x64b6) - 1); }
        memmove(w + 0x43f5, w + 0x3a, 4);
    }
    if(w[0x62c1]) memset(w + 0x36, 0, 4);
    many = mode == 6 ? 2 : mode == 8 ? 4 : 0;
    for(x = 0; x < 0x40; x += 4){
        across = rd16(w + 0x3a); down = rd16(w + 0x3c);
        for(i = 0; i < many; i++){
            wr16(w + 0x43f5 + 0x40 * i + x, rd16(w + 0x63b0 + 0x40 * i + x) + across);
            wr16(w + 0x43f7 + 0x40 * i + x, rd16(w + 0x63b2 + 0x40 * i + x) + down);
        }
        if(!w[0x44]) for(i = 0; i < 2; i++){
            wr16(w + 0x4775 + 0x40 * i + x, rd16(w + 0x6330 + 0x40 * i + x) + rd16(w + 0x36));
            wr16(w + 0x4777 + 0x40 * i + x, rd16(w + 0x6332 + 0x40 * i + x) + rd16(w + 0x38));
        }
    }
    x = (w[0x0e] >> 1) & 0x3e;
    if(!w[0x44]) return;
    wave = w[0xecb8] == 0x2e ? 0xe83f : 0xe7ff;                            /* na agua so sobe e desce */
    for(i = 0; i < 0x80; i += 4, x = (x + 2) & 0x3f){
        if(w[0xecb8] != 0x2e && w[0xecb8] != 0x37) memmove(w + 0x4775 + i, w + wave + x, 2);
        memmove(w + 0x4777 + i, w + wave + x, 2);
    }
}
/* As duas metades do desenho de um aliado. */
void mg_c1_ally_send(const uint8_t *rom, uint8_t who){
    unsigned x = 2 * who & 0xff;
    mg_hw_out16(0x4372, rd16(rom + C2(0xd2c4) + x));
    mg_hw_out16(0x2116, rd16(rom + C2(0xd2d4) + x));
    mg_hw_out16(0x4375, 0x80);
    mg_hw_out16(0x420b, 0x80);
    mg_hw_out16(0x4372, rd16(rom + C2(0xd2cc) + x));
    mg_hw_out16(0x2116, rd16(rom + C2(0xd2dc) + x));
    mg_hw_out16(0x4375, 0x80);
    mg_hw_out(0x420b, 0x80);
}
/* Bonecos, cores e desenhos, com a tela apagada. */
void mg_c1_frame_send(uint8_t *w, const uint8_t *rom){
    unsigned i, x;
    mg_hw_out(0x420c, 0);
    mg_hw_out(0x4374, 0);
    mg_hw_out(0x4377, 0);
    mg_hw_out(0x2100, 0x80);
    mg_hw_out16(0x2102, 0);
    mg_hw_out16(0x4370, 0x0400);
    mg_hw_out16(0x4372, 0x0300);
    mg_hw_out16(0x4375, 0x0220);
    mg_hw_out(0x420b, 0x80);
    mg_hw_out(0x2121, 0);
    mg_hw_out16(0x4370, 0x2202);
    send(0x7e, 0x7e00, 0xa0);
    send(0x7e, 0xec11, 0x60);
    send(0x7e, 0x7f00, 0x100);
    mg_hw_out(0x4370, 1);
    mg_hw_out(0x4371, 0x18);
    if(!w[0x62bd]){
        x = 2 * (w[0x98] & 0x1f);
        mg_hw_out16(0x4375, 0x80);
        mg_hw_out16(0x2116, rd16(rom + C2(0xd324) + x));
        mg_hw_out16(0x4372, rd16(rom + C2(0xd2e4) + x));
        mg_hw_out(0x4374, 0x7f);
        mg_hw_out(0x420b, 0x80);
        w[0x36] = w[0x98] & 3;
        mg_c1_ally_send(rom, w[0x36]);
        if(!w[0x64bb] && !(w[0x7bad] & 0x80)){
            if(w[0x7bad] != w[0x36]) mg_c1_ally_send(rom, w[0x7bad]);
            w[0x7bad] = 0xff;
        }
    }
    mg_hw_out16(0x4375, 0x40);
    mg_hw_out16(0x4372, 0x5fed);
    mg_hw_out16(0x2116, 0x4020);
    mg_hw_out(0x4374, 0x7e);
    mg_hw_out(0x420b, 0x80);
    if(!w[0x64bb]) return;
    mg_hw_out(0x4374, 0xd8);                                               /* desenho novo de uma arma */
    for(i = 0; i < 8; i += 2){
        mg_hw_out16(0x4372, rd16(w + 0x64bc + i));
        mg_hw_out16(0x2116, rd16(w + 0x64c4 + i));
        mg_hw_out16(0x4375, 0x80);
        mg_hw_out16(0x420b, 0x80);
    }
    w[0x64bb] = 0;
}

/* ---- preparo da luta ---- */
/* Uma linha de senos em $10; com `sparse` so uma de cada duas posicoes. */
static void waves_row(uint8_t *w, const uint8_t *rom, uint8_t phase, unsigned sparse){
    unsigned at = rd16(w + 0x10), y;
    w[0x12] = 0x7e;
    w[0x1b] = 0;
    wr16(w + 0x16, 2 * phase);
    y = 0;
    do{
        wr16(w + at + y, mg_c1_sine(w, rom) - 2);
        add16(w + 0x16, w + 0x16, rd16(w + 0x1a));
        y += sparse ? 4 : 2;
    }while(y != rd16(w + 0x1c));
}
void mg_c1_waves_row(uint8_t *w, const uint8_t *rom, unsigned at, uint8_t phase){
    wr16(w + 0x10, at);
    waves_row(w, rom, phase, w[0x22] & 1);
}
void mg_c1_waves_row_all(uint8_t *w, const uint8_t *rom, unsigned at){
    w[0x1a] = 0x10;
    wr16(w + 0x1c, 0x40);
    w[0x22] = 0;
    mg_c1_waves_row(w, rom, at, 0x40);
}
void mg_c1_waves_row_sparse(uint8_t *w, const uint8_t *rom, unsigned at, uint8_t phase){
    w[0x22] = 1;
    mg_c1_waves_row(w, rom, at, phase);
}
/* Oito ondas de forca crescente. */
void mg_c1_waves_build(uint8_t *w, const uint8_t *rom){
    unsigned at;
    w[0x24] = 0;
    for(at = 0xe7bf; at != 0xe9bf; at += 0x40){
        mg_c1_waves_row_all(w, rom, at);
        w[0x24] = (uint8_t)(w[0x24] + 2);
    }
}
/* Estado dos aliados que aparece na tela. */
void mg_c1_allies_status(uint8_t *w){
    unsigned x, i, y;
    wr16(w + 0x10, 0xffff);
    wr16(w + 0x12, 0xffff);
    if(!w[0x628d] && w[0xe9ef]){ wr16(w + 0x12, 0); wr16(w + 0x10, 0x38); }
    for(x = y = 0; x < 8; x += 2, y += 32){
        for(i = 0; i < 4; i++) memmove(w + 0x2eb5 + y + 2 * i, w + 0x2e78 + 8 * i + x, 2);
        wr16(w + 0x2ebd + y, rd16(w + 0x2e98 + x) & rd16(w + 0x10));
        wr16(w + 0x2ebf + y, rd16(w + 0x2ea0 + x) & rd16(w + 0x12));
    }
    w[0x10] = 0;
    for(x = 0; x < 8; x += 2) w[0x10] = (uint8_t)((((w[0x2ea1 + x] & 0x20) ^ 0x20) >> 1 | w[0x10]) >> 1);
    w[0x61ad] = w[0x10];
}
void mg_c1_allies_status_keep(uint8_t *w){
    unsigned i;
    for(i = 0; i < 4; i++) memmove(w + 0x2ec1 + 32 * i, w + 0x2ebd + 32 * i, 4);
}
/* Quais inimigos a formacao traz e onde ficam. */
void mg_c1_formation_load(uint8_t *w, const uint8_t *rom){
    const uint8_t *f;
    unsigned i, bits, high;
    wr16(w + 0x22, 0x0f);
    memmove(w + 0x24, w + 0x11e0, 2);
    mg_c1_multiply_wide(w);
    f = rom + 0xf6200 + rd16(w + 0x26);
    bits = f[14];
    high = ((unsigned)f[0] << 8 | f[1]) >> 6 & 0x3f;
    wr16(w + 0x10, high);
    w[0x2000] = f[0] >> 4;
    w[0x61aa] = f[1] & 0x3f;
    for(i = 0; i < 6; i++){
        w[0x2a] = bits & 1;
        bits >>= 1;
        w[0x28] = (uint8_t)bits;
        wr16(w + 0x80c3 + 2 * i, (f[8 + i] & 0xf0) >> 1);
        wr16(w + 0x80cf + 2 * i, (f[8 + i] & 0x0f) << 3);
        w[0x80f4 + 2 * i] = high & 1;
        high >>= 1;
        w[0x10] = (uint8_t)high;
    }
}
/* A ordem dos aliados nas janelas; na luta final do tigre some tudo. */
void mg_c1_allies_order(uint8_t *w, const uint8_t *rom){
    unsigned i, y = 0;
    memset(w + 0x64d6, 0xff, 4);
    w[0x10] = w[0x12] = 0;
    w[0x14] = (uint8_t)((w[0x2f47] ^ 0xff) & w[0x6192]);
    for(i = 0; i < 4; i++){
        if(w[0x2eae + 32 * i] != 0xff){
            w[0x12] |= 0x10;
            if(w[0x14] & 1) w[0x64d6 + y++] = w[0x10];
        }
        w[0x14] >>= 1;
        w[0x12] >>= 1;
        w[0x10]++;
    }
    w[0x201d] = w[0x12];
    w[0x61ac] = w[0x61ad] = 0;
    w[0x22] = w[0x2f4a];
    w[0x24] = 0x18;
    mg_c1_multiply(w);
    if(rom[0x10fd00 + rd16(w + 0x26)] & 1) memset(w + 0x64d6, 0xff, 4);
}
void mg_c1_allies_float(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 4; i++){
        w[0x22] = w[0x2ec6 + 32 * i];
        w[0x24] = 0x16;
        mg_c1_multiply(w);
        w[0x6286 + i] = rom[0x2d7cb5 + rd16(w + 0x26)] & 0x10;
    }
}
void mg_c1_allies_clear(uint8_t *w){
    unsigned i;
    for(i = 0; i < 4; i++) memset(w + 0x2eb5 + 32 * i, 0, 15);
    w[0x64ba] = (uint8_t)(((w[0x2e98] | w[0x2e9a] | w[0x2e9c] | w[0x2e9e]) & 8) >> 3);
}

/* ---- ordem dos alvos ---- */
/* Seis pares (posicao, numero) em $7AD0, do maior para o menor. */
void mg_c1_targets_sort(uint8_t *w){
    unsigned i, swaps;
    uint8_t keep[4];
    for(i = 0; i < 6; i++) wr16(w + 0x7ad2 + 4 * i, i);
    wr16(w + 0x10, 6);
    do{
        for(i = swaps = 0; i < 0x14; i += 4){
            if(rd16(w + 0x7ad0 + i) <= rd16(w + 0x7ad4 + i)) continue;
            swaps++;
            memcpy(keep, w + 0x7ad4 + i, 4);
            memcpy(w + 0x7ad4 + i, w + 0x7ad0 + i, 4);
            memcpy(w + 0x7ad0 + i, keep, 4);
        }
    }while(swaps);
    wr16(w + 0x14, 0);
}
/* A ordem em que o cursor passa pelos inimigos, em cada direcao. */
void mg_c1_targets_order(uint8_t *w, const uint8_t *rom){
    unsigned i, way;
    memset(w + 0x7a9e, 0xff, 0x30);
    for(i = 0; i < 4; i++){
        w[0x7ab6 + i] = w[0x7ac2 + i] = (uint8_t)i;
        w[0x7abc + i] = w[0x7ac8 + i] = (uint8_t)(3 - i);
    }
    w[0x12] = 0xff;
    for(way = 0; way < 4; way++){
        const uint8_t *place = w + (way < 2 ? 0x80c3 : 0x80cf), *size = w + (way < 2 ? 0x812f : 0x8130);
        for(i = 0; i < 6; i++) wr16(w + 0x7ad0 + 4 * i, rd16(place + 2 * i) + (way & 1 ? 8 * size[2 * i] : 0));
        mg_c1_targets_sort(w);
        for(i = 0; i < 6; i++) w[0x7a9e + 6 * way + (way & 1 ? 5 - i : i)] = w[0x7ad2 + 4 * i];
    }
    for(i = 0; i < 6; i++) for(way = 0; way < 4; way++) if(!(w[0x7a86 + 6 * way + i] & 0x80)) w[0x7b79 + way] |= rom[C1(0x7761) + w[0x7a86 + 6 * way + i]];
}
static void cursor_line(uint8_t *w, unsigned at, unsigned many){
    unsigned i;
    for(i = 0; i < many; i++) w[at + i] = (uint8_t)i;
}
void mg_c1_places_clear(uint8_t *w){
    memset(w + 0x7a86, 0xff, 0x18);
    memset(w + 0x807b, 0, 12);
}
void mg_c1_cursor_foes_left(uint8_t *w){ cursor_line(w, 0x7a86, 6); }
void mg_c1_cursor_foes_right(uint8_t *w){ cursor_line(w, 0x7a92, 6); }
void mg_c1_cursor_allies(uint8_t *w){ cursor_line(w, 0x7a8c, 4); }
static void foe_turn(uint8_t *w, unsigned x){ w[0x80f3 + x] ^= w[0x617e + x] ^ 1; }
/* Inimigos a esquerda. */
void mg_c1_places_normal(uint8_t *w){
    unsigned x;
    mg_c1_cursor_foes_left(w);
    mg_c1_cursor_allies(w);
    for(x = 0; x < 12; x += 2) w[0x807b + x] = (uint8_t)(w[0x812f + x] << 3);
}
/* Ataque pelas costas: tudo espelhado. */
void mg_c1_places_back(uint8_t *w){
    unsigned x;
    mg_c1_cursor_foes_right(w);
    mg_c1_cursor_allies(w);
    for(x = 0; x < 8; x += 2) w[0x809f + x] = 0x20;
    for(x = 0; x < 12; x += 2){
        w[0x10] = (uint8_t)(w[0x812f + x] << 3);
        w[0x80c3 + x] = (uint8_t)(0u - w[0x80c3 + x] - w[0x10]);
        foe_turn(w, x);
    }
}
/* Inimigos dos dois lados. */
void mg_c1_places_pincer(uint8_t *w){
    unsigned x, wide;
    mg_c1_cursor_allies(w);
    w[0x10] = w[0x12] = w[0x16] = 0;
    for(x = 0; x < 12; x += 2, w[0x16]++){
        wide = w[0x14] = (uint8_t)(w[0x812f + x] << 3);
        if(((w[0x80c3 + x] + wide) & 0xff) >= 0x68){
            w[0x80c3 + x] = (uint8_t)(0u - (w[0x80c3 + x] - 0x40u + wide));
            foe_turn(w, x);
            w[0x7a92 + w[0x12]++] = w[0x16];
        }else{
            w[0x807b + x] = (uint8_t)wide;
            w[0x7a86 + w[0x10]++] = w[0x16];
        }
    }
}
/* Aliados dos dois lados. */
void mg_c1_places_side(uint8_t *w){
    unsigned x;
    mg_c1_cursor_foes_right(w);
    w[0x7a98] = 0; w[0x7a99] = 1;
    w[0x7a8c] = 2; w[0x7a8d] = 3;
    w[0x80a3] = w[0x80a5] = 0x20;
    for(x = 0; x < 12; x += 2){
        w[0x12] = (uint8_t)(w[0x812f + x] << 3);
        w[0x10] = w[0x12] >> 1;
        w[0x80c3 + x] = (uint8_t)(w[0x80c3 + x] + 0x30);
        if((w[0x80c3 + x] + w[0x10]) & 0x80) w[0x807b + x] = w[0x12];
        else foe_turn(w, x);
    }
}
/* Lugar de cada inimigo conforme o tipo de encontro. */
void mg_c1_places_setup(uint8_t *w, const uint8_t *rom){
    unsigned kind;
    mg_c1_places_clear(w);
    memset(w + 0x7b79, 0, 4);
    memset(w + 0x80f3, 0, 12);
    switch(w[0x201f]){
    case 0: mg_c1_places_normal(w); break;
    case 1: mg_c1_places_back(w); break;
    case 2: mg_c1_places_pincer(w); break;
    case 3: mg_c1_places_side(w); break;
    }
    mg_c1_targets_order(w, rom);
    w[0x2eac] = w[0x7b79];
    w[0x2ead] = w[0x7b7b];
    if(rd16(w + 0x11e0) != 0x23f) return;                                  /* luta do coliseu: um inimigo so, no meio */
    w[0x10] = (uint8_t)(w[0x812f] << 3);
    w[0x12] = (uint8_t)(w[0x8130] << 3);
    wr16(w + 0x80cf, (0x80u - w[0x12]) & 0xff);
    kind = rom[0x2ce800 + w[0x2001]];
    w[0x80cf] = kind ? (uint8_t)(w[0x80cf] + rom[C1(0x1584) + ((kind - 1) & 0xff)]) : 0;
    wr16(w + 0x80c3, (((0x80u - w[0x10]) & 0xff) >> 1) + 0x18);
}
