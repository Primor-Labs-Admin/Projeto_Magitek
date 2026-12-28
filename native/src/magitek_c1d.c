/* Batalha na tela (bancos C1 e C2), quarta parte: o que cada quadro da luta
 * refaz: cursores, medidores, a ordem dos bonecos, a caixa de mensagem que abre
 * e fecha, o controle e os relogios. */
#include <string.h>
#include "magitek_c0.h"
#include "magitek_c1.h"
#include "magitek_c3.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define C1(a) (0x10000u + (a))
#define C2(a) (0x20000u + (a))
#define HIGH 0x10000u                                                      /* banco 7F */
#define ALLY(rom, who) ((rom)[C2(0xcf5b) + ((who) & 3)])                   /* 32 bytes por aliado */
/* Posicoes dos cursores: x e y (16 bits por alvo) e se a mao aponta para o outro lado. */
#define FOE_X 0x8063
#define FOE_Y 0x806f
#define FOE_FLIP 0x807b
#define ALLY_X 0x8087
#define ALLY_Y 0x8093
#define ALLY_FLIP 0x809f

static unsigned allies_here(const uint8_t *w){ return w[0x201d] & w[0x61ac] & w[0x61ad] & w[0x6193]; }
static unsigned off_screen(const uint8_t *w, unsigned x, unsigned y, unsigned i){ return (w[x + 1 + i] | w[y + 1 + i]) & 1; }

/* ---- cursores ---- */
/* O cursor que sorteia o alvo: corre por todos, cada vez mais devagar, e pisca no escolhido. */
void mg_c1_roulette(uint8_t *w, const uint8_t *rom){
    unsigned i, x, bit, allies, down = 0, step = 0;
    if(!w[0x62b5]) return;
    for(i = 0; i < 4; i++) down |= (unsigned)(w[0x2ebd + 32 * i] >> 7) << i;
    w[0x3a] = (uint8_t)~down;
    w[0x36] = (uint8_t)(allies = allies_here(w));
    if(!((w[0x92] & w[0x3a]) | allies)) return;
    if(w[0x62b9]){
        if(!(w[0x0e] & 1)) return;
        if(!--w[0x62b7]){
            memmove(w + 0x2f42, w + 0x62bb, 2);
            w[0x62b5] = 0;
            return;
        }
    }else if(!w[0x62b6]){
        if(!w[0x62ba]){
            w[0x62b7] = (uint8_t)((mg_c1_random(w, rom) & 7) + 8);
            w[0x62b6]++;
        }
        w[0x62ba]--;
        step = !(w[0x0e] & 3);
    }else if(!(w[0x0e] & 7)){
        if(--w[0x62b7]) step = 1;
        else{
            w[0x62b9]++;
            w[0x62b7] = 0x20;
        }
    }
    while(step){
        w[0x62b8]++;
        bit = mg_c1_bit(rom, w[0x62b8] & 7) & (w[0x62b8] & 8 ? allies & w[0x3a] : w[0x92]);
        if(!bit) continue;
        w[0x62bb] = (uint8_t)(w[0x62b8] & 8 ? bit : 0);
        w[0x62bc] = (uint8_t)(w[0x62b8] & 8 ? 0 : bit);
        step = 0;
    }
    wr16(w + 0x3a, 0x38e0);
    if(!w[0x62bb] && !w[0x62bc]) return;
    allies = w[0x62bb] != 0;
    x = 2 * mg_c1_bit_index(allies ? w[0x62bb] : w[0x62bc]);
    if(w[(allies ? ALLY_FLIP : FOE_FLIP) + x]) w[0x3b] = 0x78;
    if(off_screen(w, allies ? ALLY_X : FOE_X, allies ? ALLY_Y : FOE_Y, x)) w[0x36] = w[0x37] = 0xe0;
    else{
        w[0x36] = w[(allies ? ALLY_X : FOE_X) + x];
        w[0x37] = w[(allies ? ALLY_Y : FOE_Y) + x];
    }
    memmove(w + 0x300 + 4 * w[0x71], w + 0x36, 2);
    memmove(w + 0x302 + 4 * w[0x71], w + 0x3a, 2);
    w[0x71]++;
}
void mg_c1_cursors_setup(uint8_t *w){
    unsigned i;
    for(i = 0; i < 0x28; i += 4) w[0x88e6 + i] = 0x38;
    wr16(w + 0x7a6f, 0xe0e0);
    wr16(w + 0x7a71, 0xe2e0);
}
/* Uma mao em cada alvo escolhido: aliados ($7B7D) ou inimigos ($7B7E); com os dois lados, alterna. */
void mg_c1_cursors_place(uint8_t *w){
    unsigned i, allies, bits, x, y;
    for(i = 0; i < 24; i += 4){
        w[0x88f6 + i] = 0x38;
        w[0x88f3 + i] = 0;
    }
    allies = w[0x7b7f] ? !(w[0x0e] & 1) : w[0x7b7d] != 0;
    bits = allies ? w[0x7b7d] & allies_here(w) : w[0x7b7e] & w[0x92];
    x = allies ? ALLY_X : FOE_X;
    y = allies ? ALLY_Y : FOE_Y;
    for(i = 0; i < 12; i += 2, bits >>= 1){
        if(!(bits & 1)) continue;
        if(w[(allies ? ALLY_FLIP : FOE_FLIP) + i]) w[0x88f6 + 2 * i] = 0x78;
        if(off_screen(w, x, y, i) || w[y + i] >= 0xa0) continue;
        w[0x88f3 + 2 * i] = 1;
        w[0x88f4 + 2 * i] = w[x + i];
        w[0x88f5 + 2 * i] = w[y + i];
    }
    w[0x36] = (uint8_t)bits;
}
static void hide(uint8_t *w, unsigned at){ w[at] = w[at + 1] = 0xe0; }
/* Todas as maos do menu e a seta sobre quem da a ordem viram bonecos. */
void mg_c1_cursors_draw(uint8_t *w, const uint8_t *rom){
    unsigned i, x, from;
    x = 2 * w[0x62ca] & 0xff;
    if(!w[0x62be] && !w[0x62bd] && w[0x632f]){
        mg_c1_ally_lift(w, rom, 32 * w[0x62ca] & 0xff);
        if((w[0x8034 + x] | w[0x803c + x]) & 1) hide(w, 0x318);
        else{
            w[0x318] = (uint8_t)(w[0x8033 + x] - 8);
            w[0x319] = (uint8_t)(w[0x803b + x] - 0x18 + w[0x38]);
            w[0x31a] = 0x2e;
            w[0x31b] = 0x28;
        }
    }else hide(w, 0x318);
    if(w[0x7baf]){
        w[0x88e8] = w[0x7bb0];
        w[0x88e7] = 1;
        if(rd16(w + 0x7bb1) >= rd16(w + 0x7bb3) && rd16(w + 0x7bb1) < 0xca) w[0x88e9] = w[0x7bb1];
        else w[0x88e7] = 0;
    }else w[0x88e7] = 0;
    w[0x88eb] = 0;
    if(w[0x7bb5]){
        w[0x88ec] = w[0x7bb6];
        w[0x88eb]++;
        w[0x88ed] = w[0x7bb7];
    }
    for(i = 0; i < 16; i += 4){
        if(!w[0x88e3 + i]){ hide(w, 0x4f0 + i); continue; }
        memmove(w + 0x4f0 + i, w + 0x88e4 + i, 2);
        if(i < 12){
            w[0x4f3 + i] = w[0x88e6 + i];
            w[0x4f2 + i] = w[0x7a6f + i / 4];
        }else{
            w[0x36] = w[0x0e] >> 3 & 2;
            from = (4 * w[0x88e6 + i] + w[0x36]) & 0xff;
            memcpy(w + 0x4f2 + i, rom + C1(0xb534) + from, 2);
        }
    }
    mg_c1_cursors_place(w);
    for(i = 0; i < 24; i += 4){
        if(!w[0x88f3 + i]){ hide(w, 0x300 + i); continue; }
        memmove(w + 0x300 + i, w + 0x88f4 + i, 2);
        w[0x303 + i] = w[0x88f6 + i];
        w[0x302 + i] = 0xe0;
    }
}

/* ---- a ordem dos bonecos ---- */
static unsigned ally_ready(uint8_t *w, const uint8_t *rom, unsigned slot){
    unsigned x = ALLY(rom, slot);
    w[0x2c] = (uint8_t)mg_c1_bit(rom, slot & 3);
    return (w[0x201d] & w[0x61ac] & w[0x2c]) && w[0x2eae + x] != 0xff && !(w[0x2ec0 + x] & 0x20);
}
/* Devolve o numero de quem foi desenhado; com $62BD ligado, o proprio $62BD (resto de conta do original). */
unsigned mg_c1_ally_layer(uint8_t *w, const uint8_t *rom, uint8_t who){
    unsigned slot = who & 3, x = ALLY(rom, who);
    if(!ally_ready(w, rom, slot)) return who;
    mg_c1_target_numbers(w, rom, who);
    w[0x36] = who;
    if(w[0x62bd]) return w[0x62bd];
    if(w[0x64ba]){
        mg_c1_ally_draw(w, rom, who);
        mg_c1_ally_step(w, rom, who);
        mg_c1_armor_draw(w, rom, who);
        return who;
    }
    mg_c1_ally_notice_draw(w, rom, who);
    mg_c1_ally_draw(w, rom, who);
    w[0x36] = (uint8_t)slot;
    if(mg_c1_bit(rom, slot) & w[0x619c]){                                  /* reflexo embaixo dos pes */
        uint8_t kept[4];
        memcpy(kept, w + 0x61b9 + x, 2);
        memcpy(kept + 2, w + 0x61bd + x, 2);
        wr16(w + 0x61b9 + x, rd16(w + 0x61b9 + x) + 0x18);
        w[0x61bd + x] = (w[0x61bd + x] & 0xcf) | 0xa0;
        mg_c1_ally_draw(w, rom, (uint8_t)slot);
        memcpy(w + 0x61bd + x, kept + 2, 2);
        memcpy(w + 0x61b9 + x, kept, 2);
    }
    mg_c1_ally_step(w, rom, who);
    mg_c1_ally_trail(w, who);
    mg_c1_ally_shadow(w, rom, who);
    return who;
}
/* A copia deslocada de quem tem a imagem ao lado, um aliado por quadro. */
void mg_c1_ally_image(uint8_t *w, const uint8_t *rom){
    unsigned slot = w[0x7b68], x = ALLY(rom, slot);
    if(!ally_ready(w, rom, slot) || !(w[0x2ec2 + x] & 4)) return;
    w[0x7b69] = 1;
    mg_c1_ally_draw(w, rom, (uint8_t)slot);
    w[0x7b69] = 0;
}
void mg_c1_foe_layer(uint8_t *w, const uint8_t *rom){
    unsigned who = w[0x88d2], x = 2 * who, list = rd16(rom + C2(0xce93) + x);
    w[0x7b] = (uint8_t)who;
    mg_c1_objects_owned_front(w, rom, list);
    mg_c1_target_numbers(w, rom, (uint8_t)who);
    w[0x60] = w[0x71];
    if(mg_c1_bit(rom, who) & w[0x88d1] & w[0x201e] & w[0x61ab] & w[0xe9e6] & w[0x6191]){
        mg_c1_foe_sprites(w, rom);
        x = 2 * (who & 7);
        if(mg_c1_bit(rom, who & 7) & w[0x619d]){                           /* reflexo, de cabeca para baixo */
            unsigned y = rd16(w + 0x80cf + x), part = w[0x80dc + x], look = w[0x80f3 + x];
            wr16(w + 0x36, 8 * w[0x8130 + x]);
            wr16(w + 0x80cf + x, y + rd16(w + 0x36));
            w[0x80f3 + x] = (look ^ w[0x617e + x]) | 2;
            w[0x80dc + x] = (part & 0xcf) | 0x20;
            mg_c1_foe_sprites(w, rom);
            w[0x80f3 + x] = (uint8_t)(look ^ w[0x617e + x]);                 /* o original devolve o valor ja virado */
            w[0x80dc + x] = (uint8_t)part;
            wr16(w + 0x80cf + x, y);
        }
    }
    w[0x71] = w[0x60];
    mg_c1_objects_owned_back(w, rom, list);
}
static void objects_over(uint8_t *w, const uint8_t *rom, unsigned x){
    w[0x7b0d] = 1;
    mg_c1_objects_front(w, rom, x);
}
/* Todos os bonecos, de tras para a frente, na ordem de $7A47. */
void mg_c1_layers_draw(uint8_t *w, const uint8_t *rom){
    unsigned i, who, list;
    if(w[0x7b0c]){
        w[0x7b0c] = 0;
        memmove(w + 0x7a47, w + 0x7a1f, 40);
    }
    mg_c1_allies_slant(w);
    for(i = w[0x62b0] ? 0x530 : 0x520; i < 0x550; i += 0x10) objects_over(w, rom, i);
    for(i = 0; i < 10; i++){
        w[0x7b0d] = w[0x7b0e];
        who = w[0x7a49 + 4 * i];
        if(who < 4){
            w[0x7b] = (uint8_t)(who | 0x80);
            list = rd16(rom + C2(0xce8b) + 2 * who);
            w[0x7b0d] = w[0x7b0f];
            mg_c1_objects_owned_front(w, rom, list);
            if((mg_c1_ally_layer(w, rom, (uint8_t)(who | 0x80)) & 0x7f) == w[0x7b68]) mg_c1_ally_image(w, rom);
            mg_c1_objects_owned_back(w, rom, list);
        }else if(who < 10){
            unsigned bit = mg_c1_bit(rom, who - 4);
            w[0x88d2] = (uint8_t)(who - 4);
            if(bit & (w[0x62af] | (w[0x201e] & w[0x61ab]))) mg_c1_foe_layer(w, rom);
        }
    }
    if(w[0x62b0]) objects_over(w, rom, 0x520);
    w[0x7b68] = (w[0x7b68] + 1) & 3;
}
/* Com $7B67, quem esta na camada de fundo nao vira boneco. */
void mg_c1_layers_draw_some(uint8_t *w, const uint8_t *rom){
    mg_c1_foes_hidden_keep(w);
    w[0x88d1] = (uint8_t)~w[0x88d1] & w[0x201e] & w[0x61ab];
    mg_c1_layers_draw(w, rom);
}
void mg_c1_scene_draw(uint8_t *w, const uint8_t *rom){
    unsigned i, who, there;
    w[0x88d1] = w[0x201e] & w[0x61ab] & w[0x60ab];
    for(i = 0; i < 4; i++){                                                /* numeros de quem ja saiu somem */
        if(!(w[0x631a + i] & 0x7f)) continue;
        who = w[0x631e + i];
        there = who >= 4 ? mg_c1_bit(rom, who - 4) & w[0x88d1] : mg_c1_bit(rom, who) & w[0x201d] & w[0x61ac];
        if(!there) w[0x631a + i] = 0;
    }
    if(w[0x7b67]) mg_c1_layers_draw_some(w, rom);
    else mg_c1_layers_draw(w, rom);
}

/* ---- janelas ---- */
/* Oito casas de uma linha da janela, com os dois desenhos de $7BD2. */
void mg_c1_window_row(uint8_t *w, unsigned x){
    unsigned at = (rd16(w + 0x7bdb) ? 0x43f5 : 0x4775) + x, i;
    for(i = 0; i < 16; i += 4) memmove(w + at + i, w + 0x7bd2, 4);
}
/* A janela abre do meio para cima e para baixo. */
void mg_c1_window_open(uint8_t *w){
    if(!w[0x7bd1] || w[0x7bbb]) return;
    mg_c1_window_row(w, rd16(w + 0x7bd7));
    mg_c1_window_row(w, rd16(w + 0x7bd9));
    wr16(w + 0x7bd7, rd16(w + 0x7bd7) - 0x10);
    wr16(w + 0x7bd9, rd16(w + 0x7bd9) + 0x10);
    if(!--w[0x7bd6]) w[0x7bd1] = 0;
}
/* Copia byte a byte, do menor para o maior: as areas podem se cobrir. */
static void move(uint8_t *w, unsigned from, unsigned to, unsigned count){
    while(count--) w[to++ & 0xffff] = w[from++ & 0xffff];
}
/* A janela fecha: devolve duas linhas do que estava embaixo por quadro. */
void mg_c1_window_close(uint8_t *w){
    unsigned size = rd16(w + 0x7bec) + 1, i;
    if(!w[0x7bdd] || w[0x7bbb]) return;
    if(!w[0x7bee]){
        if(!w[0x7beb]){
            w[0x7beb]++;
            move(w, rd16(w + 0x7be9), 0x55d5, size);
        }
        move(w, rd16(w + 0x7bde), rd16(w + 0x7be0), 16);
        move(w, rd16(w + 0x7be2), rd16(w + 0x7be4), 16);
        for(i = 0; i < 4; i += 2){
            wr16(w + 0x7bde + i, rd16(w + 0x7bde + i) - 16);
            wr16(w + 0x7be2 + i, rd16(w + 0x7be2 + i) + 16);
        }
        if(!--w[0x7be6]){
            w[0x7bdd] = 0;
            move(w, 0x55d5, rd16(w + 0x7be7), rd16(w + 0x7bec) + 1);
        }
    }
    w[0x7bee] = 0;
}
static void send(unsigned from, unsigned to, unsigned size){
    mg_hw_out16(0x2116, to);
    mg_hw_out16(0x4372, from);
    mg_hw_out16(0x4375, size);
    mg_hw_out(0x420b, 0x80);
}
static void words(const uint8_t *w, unsigned to, unsigned from, unsigned count){
    unsigned i;
    mg_hw_out16(0x2116, to);
    for(i = 0; i < count; i++) mg_hw_out16(0x2118, rd16(w + from + 2 * i));
}
/* Os nomes e numeros da janela de baixo: uma linha por aliado, em tres tamanhos de tela. */
void mg_c1_status_send(uint8_t *w){
    unsigned slot, i, at;
    mg_hw_out(0x4374, 0x7e);
    mg_hw_out16(0x2116, 0x6ab7);
    mg_hw_out16(0x4375, 14);
    mg_hw_out16(0x4372, 0x5d15);
    mg_hw_out(0x420b, 0x80);
    mg_hw_out16(0x2116, 0x6af7);
    mg_hw_out16(0x4375, 14);
    mg_hw_out16(0x4372, 0x5d23);
    mg_hw_out(0x420b, 0x80);
    if(w[0x7b81]){
        words(w, 0x7a24, 0x5dd9, 8);
        words(w, 0x7a64, 0x7a73, 8);
        w[0x7b81] = 0;
    }
    mg_hw_out(0x4370, 1);
    mg_hw_out(0x4371, 0x18);
    mg_hw_out(0x4374, 0x7e);
    if(w[0x629b]){
        w[0x629b] = 0;
        slot = w[0x98] >> 1 & 3;
    }else slot = (w[0x7b9a] - 1) & 3;
    for(i = 0; i < 3; i++) send(0x5c51 + 24 * slot, 0x7839 + 0x40 * slot + 0x100 * i, 12);
    if(!w[0x7b9c]) return;
    w[0x7b9c] = 0;
    if(w[0x7b9d] == 0xff) return;
    slot = 2 * w[0x7b9d] & 0xff;
    at = 0x5c0d + 8 * slot;
    slot = slot << 2 & 0xff;
    for(i = 0; i < 3; i++) words(w, 0x7835 + 0x40 * (slot >> 3) + 0x100 * i, at, 4);
    wr16(w + 0x36, 0);
}
void mg_c1_status_update(uint8_t *w){
    if(w[0x7ba9]){
        wr16(w + 0x36, 0x80);
        mg_c1_video_send(w, 0x7e, 0x5e4d, rd16(w + 0x7baa));
        w[0x7ba9] = 0;
    }
    if(!(w[0x6285] & 0x80)) mg_c1_status_send(w);
}

/* ---- relogios e controle ---- */
/* A tela abre aos poucos, linha por linha a partir do meio. */
void mg_c1_curtain_step(uint8_t *w){
    unsigned x, y, v = 0xe0;
    if(!w[0xe9f6]) return;
    if((w[0xe9f9] & 15) != 15) w[0xe9f9] = (uint8_t)((w[0xe9f9] & 15) + 1);
    y = 2 * w[0xe9f7] & 0xff;
    x = 2 * w[0xe9f8] & 0xff;
    do{
        w[0xea31 + y] = w[0xea33 + y] = w[0xeacb + x] = w[0xeacd + x] = (uint8_t)v;
        if(v != 0xff) v++;
        x = (x + 4) & 0xff;
        y = (y - 4) & 0xff;
    }while(y);
    w[0xe9f8] += 2;
    w[0xe9f7] -= 2;
    if(!w[0xe9f7]) w[0xe9f6] = 0;
}
/* Divide $2C por $2E: quociente em $30, resto em $32. */
void mg_c1_divide(uint8_t *w, unsigned carry){
    unsigned a = rd16(w + 0x2c), b = rd16(w + 0x2e);
    wr16(w + 0x30, a && b ? a / b : 0);
    wr16(w + 0x32, a && b ? a % b : 0);
    if(a && b) wr16(w + 0x2c, carry << 15);
}
/* O relogio que aparece em algumas lutas: minutos e segundos do relogio do campo. */
void mg_c1_clock_draw(uint8_t *w){
    if(!(w[0xecef] & 0x40)) return;
    if(w[0x628f]){ w[0x628f]--; return; }
    w[0x628f] = 0x3c;
    memmove(w + 0x2c, w + 0x1189, 2);
    wr16(w + 0x2e, 60);
    mg_c1_divide(w, 0);
    memmove(w + 0x2c, w + 0x30, 2);
    wr16(w + 0x2e, 60);
    mg_c1_divide(w, 0);
    w[0x6292] = (uint8_t)(w[0x30] % 10 + 0xb4);
    w[0x6290] = w[0x30] < 10 ? 0xff : (uint8_t)(w[0x30] / 10 + 0xb4);
    w[0x6298] = (uint8_t)(w[0x32] % 10 + 0xb4);
    w[0x6296] = (uint8_t)(w[0x32] / 10 + 0xb4);
    w[0x6294] = 0xc1;
}
void mg_c1_clocks_step(uint8_t *w){
    w[0x2f45] = 0;
    mg_c1_curtain_step(w);
    if(!((w[0x2f4b] & 1) | w[0x629a] | w[0xe9ef]) && (w[0x0a] & 0x30) == 0x30) w[0x2f45]++;    /* L e R: fugir */
    wr16(w + 0x0e, rd16(w + 0x0e) + 1);
    mg_c1_clock_draw(w);
    w[0x47] = 0;                                                           /* solta quem esperava o quadro */
    if(!w[0x62ab]) mg_c0_timers(w);
}
void mg_c1_pad_read(uint8_t *w, const uint8_t *rom){
    unsigned now, held;
    w[0x201] = w[0x62ca] & 3;
    mg_c3_pad_battle(w, rom);
    now = rd16(w + 4);
    memmove(w + 4, w + 0x0a, 2);
    wr16(w + 0x0a, now);
    held = (~rd16(w + 0x6266) & now & 0xf0f0) | (now & 0x0f0f);
    wr16(w + 0x6268, held);
    wr16(w + 0x6266, now);
}

/* ---- fundo e cores que mudam sozinhos (banco C2) ---- */
/* Um oitavo do desenho do fundo por quadro. */
void mg_c1_ground_send(uint8_t *w, const uint8_t *rom){
    unsigned part = w[0x0e] & 7;
    if(!w[0x9a]) return;
    mg_hw_out(0x4374, rom[C2(0xe4e3) + part]);
    mg_hw_out16(0x2116, rd16(rom + C2(0xe4c3) + 2 * part));
    mg_hw_out16(0x4372, rd16(rom + C2(0xe4d3) + 2 * part));
    mg_hw_out16(0x4375, 0x800);
    mg_hw_out(0x4370, 1);
    mg_hw_out(0x4371, 0x18);
    mg_hw_out(0x420b, 0x80);
}
/* Gira `count` cores a partir de `at`; $`copy` guarda duas voltas. */
static void colors_turn(uint8_t *w, unsigned at, unsigned copy, unsigned count, unsigned step){
    memmove(w + copy, w + at, 2 * count);
    memmove(w + copy + 2 * count, w + at, 2 * count);
    memmove(w + at, w + copy + 2 * (step & (count - 1)), 2 * count);
}
/* As cores do fundo da vez e o movimento proprio de cada lugar ($ECB8). */
void mg_c1_ground_animate(uint8_t *w, const uint8_t *rom){
    unsigned i, v, step = rd16(w + 0x0e);
    for(i = 0; i < 3; i++) memmove(w + 0xec11 + 32 * i, w + 0x7ea0 + 32 * i, 32);
    switch(w[0xecb8] & 0x3f){
    case 0x07: wr16(w + 0x64b2, rd16(w + 0x64b2) + 6); break;
    case 0x0d:
        colors_turn(w, 0xec13, 0xec71, 4, ~(step >> 3));
        colors_turn(w, 0xec1b, 0xec81, 4, ~(step >> 3));
        break;
    case 0x0f: case 0x21: wr16(w + 0x64b0, rd16(w + 0x64b0) - 4); break;
    case 0x1f:
        colors_turn(w, 0xec13, 0xec71, 8, step >> 2);
        wr16(w + 0x64b2, rd16(w + 0x64b2) + 6);
        break;
    case 0x2c:                                                             /* sacode ao acaso */
        v = rd16(w + 0x64b0) - 8;
        wr16(w + 0x64b0, v);
        v = (v & 0xff00) | w[0x72]++;
        wr16(w + 0x64b2, rd16(rom + C2(0xb0c5) + 2 * (rom[0xfd00 + v] & 3)));
        break;
    case 0x2e:
        colors_turn(w, 0xec13, 0xec71, 8, step >> 3);
        colors_turn(w, 0xec53, 0xec91, 8, step >> 3);
        break;
    case 0x36:                                                             /* o chefe balanca com o chao */
        if(!w[0x9a] && !w[0x9b]) break;
        v = rd16(rom + C2(0xb13e) + 2 * (step & 7));
        wr16(w + 0x64b4, v + 0xfff0);
        wr16(w + 0x80c3, v + 0x10);
        break;
    default: break;
    }
}
/* Para que lado cada um olha, um bit por alvo, para as regras da batalha. */
void mg_c1_facing_keep(uint8_t *w){
    unsigned i, bits;
    for(bits = 0, i = 0; i < 4; i++) bits |= (unsigned)(w[0x7b10 + i] & 1) << i;
    w[0x2f50] = (uint8_t)bits;
    for(bits = 0, i = 0; i < 6; i++) bits |= (unsigned)(~(w[0x80f3 + 2 * i] ^ w[0x617e + 2 * i]) & 1) << i;
    w[0x2f51] = (uint8_t)bits;
}
static unsigned count_tile(uint8_t *w, unsigned from, unsigned to){
    unsigned i;
    for(i = 0; i < 32; i++) w[HIGH + ((to + i) & 0xffff)] = w[HIGH + ((from + i) & 0xffff)];
    return (to + 32) & 0xffff;
}
/* O numero da condenacao, normal e espelhado, para ficar sobre o aliado. */
void mg_c1_doom_number(uint8_t *w, const uint8_t *rom, uint8_t who){
    unsigned v = (w[0x202a + who] - 1) & 0xff, at;
    w[0x10] = (uint8_t)(v % 10);
    wr16(w + 0x12, v / 10);
    at = count_tile(w, rd16(rom + C2(0xbfff) + 2 * w[0x12]), rd16(rom + C2(0xbf43) + 2 * who));
    count_tile(w, rd16(rom + C2(0xbfff) + 2 * w[0x10]), at);
    at = count_tile(w, rd16(rom + C2(0xc013) + 2 * w[0x10]), rd16(rom + C2(0xbf4b) + 2 * who));
    count_tile(w, rd16(rom + C2(0xc013) + 2 * w[0x12]), at);
    wr16(w + 0x14, 0);
}
/* Um aliado a cada quatro quadros: o numero dele, ou nada. */
void mg_c1_doom_numbers(uint8_t *w, const uint8_t *rom){
    unsigned who = w[0xe9db] >> 2 & 3, to;
    if(!(w[0xe9db] & 3)){
        if(w[0x202a + who]) mg_c1_doom_number(w, rom, (uint8_t)who);
        else{
            to = rd16(rom + C2(0xbf43) + 2 * who);
            memset(w + HIGH + to, 0, 64);
            memset(w + HIGH + to + 0x100, 0, 64);
        }
    }
    w[0xe9db]++;
}
