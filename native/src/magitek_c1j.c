/* Batalha na tela (banco C1), decima parte: o roteiro das pecas de um golpe.
 * Cada peca desenhada (fileiras de 16 bytes, a escolhida em $7AF6) segue um
 * roteiro proprio em $5B; aqui estao os comandos que qualquer golpe pode usar:
 * andar, mirar, esperar, clarear e escurecer cores, ondular e recortar a tela. */
#include <string.h>
#include "magitek_c1.h"
#include "magitek_hw.h"
#include "magitek_c1_piece.h"

/* ---- contas ---- */
/* Seno de `angle` (256 passos por volta) vezes $24, com sinal, em $28. */
void mg_c1_polar(uint8_t *w, const uint8_t *rom, uint8_t angle){
    unsigned v = rd16(rom + C2(0xfc6d) + 2 * angle), minus = v & 0x8000, high;
    if(minus) v ^= 0xffff;
    wr16(w + 0x22, v);
    wr16(w + 0x26, (v & 0xff) * w[0x24]);
    wr16(w + 0x28, 0);
    add16(w + 0x27, (v >> 8) * w[0x24]);
    high = w[0x27] >> 7;
    wr16(w + 0x26, rd16(w + 0x26) << 1);
    wr16(w + 0x28, rd16(w + 0x28) << 1 | high);
    if(minus) wr16(w + 0x28, 0u - rd16(w + 0x28));
}
/* De ($7F, $80) ate ($7D, $7E): o rumo em $85 e a distancia em $86. */
void mg_c1_aim(uint8_t *w, const uint8_t *rom){
    unsigned i, minus[2], n;
    for(i = 0; i < 2; i++){
        minus[i] = w[0x7d + i] < w[0x7f + i];
        w[0x81 + 2 * i] = (uint8_t)(w[0x7d + i] - w[0x7f + i]);
        w[0x82 + 2 * i] = minus[i] ? 0xff : 0;
        wr16(w + 0x88 + 2 * i, minus[i] ? (uint8_t)(0u - w[0x81 + 2 * i]) : w[0x81 + 2 * i]);
    }
    n = (rd16(w + 0x8a) & 0xfff8) * 4 + (rd16(w + 0x88) >> 3);
    wr16(w + 0x8c, n);
    memmove(w + 0x86, w + 0xf800 + 2 * n, 2);
    n = rom[C2(0xc945) + n];
    w[0x85] = (uint8_t)(minus[0] ? (minus[1] ? n : 0u - n) : (minus[1] ? 0x80 - n : 0x80 + n));
}
/* O mesmo seno com um byte, estendido em $22. */
void mg_c1_wave(uint8_t *w, const uint8_t *rom, uint8_t angle){
    unsigned v = mg_c1_turn_sine(w, rom, angle);
    wr16(w + 0x22, v & 0x80 ? v | 0xff00 : v);
}
static unsigned light_part(uint8_t *w, unsigned color, unsigned mask, unsigned give){
    unsigned v = ((color & mask) + rd16(w + give)) & 0xffff;
    wr16(w + 0x28, v);
    return v & (mask == 0x7c00 ? 0x83ffu : 0x7fff & ~mask) ? color | mask : (color & ~mask) | v;
}
unsigned mg_c1_light_color(uint8_t *w, unsigned color){
    color = light_part(w, color & 0x7fff, 0x1f, 0x22);
    color = light_part(w, color, 0x3e0, 0x24);
    color = light_part(w, color, 0x7c00, 0x26);
    wr16(w + 0x2a, color);
    return color;
}
/* $12 cores a partir de $10, mais claras. */
void mg_c1_colors_light(uint8_t *w){
    unsigned x = rd16(w + 0x10), n;
    w[0x13] = w[0x15] = 0;
    mg_c1_dark_setup(w);
    n = rd16(w + 0x12);
    do{ wr16(w + 0x7e00 + x, mg_c1_light_color(w, rd16(w + 0x7c00 + x))); x += 2; }while(--n);
    wr16(w + 0x12, 0);
}

/* ---- andar em linha reta ---- */
/* Anda $26 pontos no eixo maior e, no outro, o que sobrar da divisao em $28. */
static void line_steps(uint8_t *w, unsigned pos, unsigned add, unsigned whole, int by){
    unsigned v, at = rd16(w + pos), n = rd16(w + 0x26);
    if(w[add]){
        do{
            v = (rd16(w + 0x28) + w[add]) & 0xffff;
            if(v >= w[whole]){ v -= w[whole]; at += (unsigned)by; }
            wr16(w + 0x28, v);
            n = (n - 1) & 0xffff;
        }while(n);
        wr16(w + 0x26, 0);
    }
    wr16(w + pos, at);
}
static void line_walk(uint8_t *w, int away){
    unsigned tall;
    int x = *piece(w, SIGN_X) & 0x80 ? -1 : 1, y = *piece(w, SIGN_Y) & 0x80 ? -1 : 1;
    if(away){ x = -x; y = -y; }
    w[0x22] = *piece(w, FAR);
    w[0x24] = *piece(w, FAR_Y);
    w[0x23] = w[0x25] = w[0x29] = 0;
    tall = w[0x22] < w[0x24];
    if(!tall) add16(w + 0x10, (unsigned)x * rd16(w + 0x26));
    else add16(w + 0x12, (unsigned)y * rd16(w + 0x26));
    w[0x28] = *piece(w, REST);
    if(!tall) line_steps(w, 0x12, 0x24, 0x22, y);
    else line_steps(w, 0x10, 0x22, 0x24, x);
    *piece(w, REST) = w[0x28];
}
void mg_c1_line_away(uint8_t *w){ line_walk(w, 1); }
void mg_c1_line_toward(uint8_t *w){ line_walk(w, 0); }
/* Quanto do caminho ja foi, de 0 a 255, vira a altura do pulo. */
static void jump_height(uint8_t *w, const uint8_t *rom, unsigned whole, unsigned size){
    wr16(w + 0x24, whole ? 0xffff / whole : 0xffff);
    mg_c1_multiply_wide(w);
    wr16(w + 0x24, size);
    mg_c1_polar(w, rom, (uint8_t)((w[0x27] >> 1) + 0x80));
}
/* A diferenca entre os pontos ($614C, $614D) e ($614E, $614F). */
void mg_c1_points_between(uint8_t *w){
    unsigned i;
    memset(w + 0x6150, 0, 4);
    for(i = 0; i < 2; i++){
        unsigned a = w[0x614c + i], b = w[0x614e + i];
        if(a == b) continue;
        w[0x6150 + i] = a > b ? 0xff : 1;
        w[0x6152 + i] = (uint8_t)(a > b ? a - b : b - a);
    }
}
static void point_of(uint8_t *w, unsigned who, unsigned to, unsigned down){
    unsigned y;
    if(who & 0x80){
        y = foe_of(who & 0x7f);
        w[to] = w[0x800f + y];
        w[to + 1] = (uint8_t)(w[0x8027 + y] + down);
    }else{
        y = 2 * (who & 3);
        w[to] = w[0x8033 + y];
        w[to + 1] = (uint8_t)(w[0x8043 + y] + down);
    }
}
void mg_c1_line_ends(uint8_t *w){
    point_of(w, *piece(w, FROM), 0x614c, 0);
    point_of(w, *piece(w, TO), 0x614e, 4);
}
static void line_setup(uint8_t *w){
    uint8_t n;
    mg_c1_points_between(w);
    again(w);
    memmove(piece(w, SIGN_X), w + 0x6150, 4);
    n = w[0x6152] > w[0x6153] ? w[0x6152] : w[0x6153];
    *piece(w, LEFT) = *piece(w, RADIUS) = n;
    *piece(w, REST) = *piece(w, ANGLE) = 0;
}

/* ---- quem faz ---- */
/* $7AF8: a fileira de 32 bytes do personagem que faz o golpe. */
unsigned mg_c1_piece_ally(uint8_t *w){ unsigned y = *piece(w, FROM) << 5 & 0xff; wr16(w + 0x7af8, y); return y; }
static unsigned bits_side(const uint8_t *w, unsigned who){                    /* o lado para onde olha */
    unsigned y;
    if(!(who & 0x80)) return w[0x7b10 + who];
    y = foe_of(who & 0x7f);
    return w[0x80f3 + y] ^ w[0x617e + y] ^ 1u;
}
/* Vira aos poucos para o rumo $85; $22 = quantos passos agora, $60AF = o maximo. */
void mg_c1_turn_amount(uint8_t *w){
    unsigned n = (w[0x85] - *piece(w, AIM)) & 0xff;
    if(n & 0x80) n = 0x100 - n;
    w[0x22] = (uint8_t)(n < w[0x60af] ? n : w[0x60af]);
    if(w[0x60af] < 0x10 && !(++w[0x60b0] & w[0x24])) w[0x60af]++;
}
static void turn_to(uint8_t *w, uint8_t slow){
    uint8_t *aim = piece(w, AIM);
    w[0x24] = slow;
    mg_c1_turn_amount(w);
    *aim = (uint8_t)((w[0x85] - *aim) & 0x80 ? *aim - w[0x22] : *aim + w[0x22]);
}
static uint8_t whole_or_edge(unsigned v){ return (uint8_t)(v & 0x100 ? 0xff : v); }
void mg_c1_ally_aim(uint8_t *w, const uint8_t *rom){
    unsigned y = mg_c1_piece_ally(w);
    wr16(w + 0x22, rd16(w + 0x61b7 + y) + rd16(w + 0x61c5 + y) + rd16(w + 0x61d4 + y));
    wr16(w + 0x24, rd16(w + 0x61b9 + y) + rd16(w + 0x61c7 + y));
    w[0x7d] = whole_or_edge(rd16(w + 0x22));
    w[0x7e] = whole_or_edge(rd16(w + 0x24));
    w[0x7f] = *piece(w, END_X);
    w[0x80] = *piece(w, END_Y);
    mg_c1_aim(w, rom);
}

/* ---- recortes da tela ---- */
void mg_c1_cut_clear(uint8_t *w){ unsigned i; for(i = 0; i < 0x200; i += 2) wr16(w + 0x961f + i, 0xff); }
static uint8_t cut_left(unsigned x, unsigned n){ return (uint8_t)(x < n + 8 ? 8 : x - n); }
static uint8_t cut_right(unsigned x, unsigned n){ return (uint8_t)(x + n >= 0xf7 ? 0xf7 : x + n); }
static void cut_put(uint8_t *w, unsigned at, unsigned value){ mg_hw_wram_put(w, (uint8_t)value); w[at] = (uint8_t)value; }
/* Uma linha do circulo com `n` de meia largura; `kind` diz como ela sai. */
static uint8_t cut_line(uint8_t *w, unsigned kind, uint8_t x, unsigned n){
    unsigned left = cut_left(w[0x16], n), right = cut_right(w[0x18], n), odd = w[0x26] & 1;
    switch(kind){
    case 2: case 5: case 8:                                                 /* so a largura, para ondular depois */
        cut_put(w, 0x961f + x, 0u - n);
        cut_put(w, 0x9620 + x, n);
        return x - 2;
    case 4:                                                                 /* linhas em dobro */
        mg_hw_wram_put(w, w[0x22] = (uint8_t)left);
        w[0x961f + x] = w[0x9621 + x] = (uint8_t)left;
        mg_hw_wram_put(w, w[0x23] = (uint8_t)right);
        w[0x9620 + x] = w[0x9622 + x] = (uint8_t)right;
        mg_hw_wram_put(w, w[0x22]);
        mg_hw_wram_put(w, w[0x23]);
        return x - 4;
    case 6:                                                                 /* linha sim, linha nao */
        w[0x26]++;
        if(odd) return x;
        break;
    case 7:                                                                 /* so de um lado do meio */
        w[0x26]++;
        if(!odd) break;
        w[0x961f + x] = (uint8_t)left;
        w[0x9620 + x] = (uint8_t)right;
        return x - 2;
    }
    cut_put(w, 0x961f + x, left);
    cut_put(w, 0x9620 + x, right);
    return x - 2;
}
/* As linhas do recorte ondulam: passo, tamanho e avanco conforme o tipo. */
static void cut_wave(uint8_t *w, const uint8_t *rom, uint8_t speed, uint8_t size, uint8_t step){
    unsigned y, v, x;
    w[0x961c] = speed;
    w[0x961e] = size;
    w[0x961d] = step;
    w[0x26] = w[0x961a] = (uint8_t)(w[0x961a] + speed);
    w[0x24] = size;
    w[0x28] = step;
    for(y = 0; y < 0x200; y += 2){
        w[0x26] += step;
        if(!w[0x9620 + y]) continue;
        w[0x22] = (uint8_t)(mg_c1_turn_sine(w, rom, w[0x26]) + w[0x16]);
        v = w[0x961f + y] + w[0x22];                                          /* aqui a conta passa de 255 de proposito */
        w[0x961f + y] = (uint8_t)(v < 0x108 ? 8 : v);
        x = w[0x9620 + y] + w[0x22];
        w[0x9620 + y] = (uint8_t)(x >= 0xf7 ? 0xf7 : x);
    }
}
/* O recorte pronto passa para a tabela das linhas, a partir de $9615. */
void mg_c1_cut_place(uint8_t *w){
    unsigned h = w[0x9615], x, y;
    if(h > 0x80){
        wr16(w + 0x22, (h - 0x80) * 4);
        for(x = 0; x < rd16(w + 0x22); x += 4) wr16(w + 0x9a21 + x, w[0x961b] == 3 ? rd16(w + 0x961f) : 0xff);
    }
    for(x = 4 * h, y = 0; x != 0x45c; x += 4){
        wr16(w + 0x9821 + x, y < 0x1fe ? rd16(w + 0x961f + y) : 0xff);
        if(y < 0x1fe) y += 2;
    }
    w[0x6197]++;
}
/* Circulo de raio $9613 com centro em ($9614, $9615); $961B e o tipo. */
void mg_c1_cut_circle(uint8_t *w, const uint8_t *rom){
    unsigned kind = w[0x961b], i;
    uint8_t a, x, y = 0, *half = w + 0x9e1f;
    mg_c1_cut_clear(w);
    if(!(w[0x9613] & 0x7f)) return;
    w[0x14] = w[0x1e] = w[0x9613] & 0x7f;
    w[0x1a] = w[0x9614];
    w[0x20] = 0;
    w[0x24] = w[0x9619];
    if(kind == 8 || kind == 5 || kind == 2){
        w[0x24] = w[0x14];
        w[0x24] = mg_c1_turn_sine(w, rom, w[0x961a]);
        w[0x14] = w[0x1e] = (uint8_t)(w[0x14] + w[0x24]);
    }
    for(w[0x12] = 0xff; w[0x1e] >= w[0x20]; w[0x12] = a){                     /* a meia largura de cada linha */
        half[y++] = w[0x1e];
        w[0x10] = (uint8_t)(2 * w[0x20]++ - 1);
        a = w[0x14] = (uint8_t)(w[0x14] - w[0x10]);
        if(a < w[0x12]) continue;
        w[0x1e]--;
        a = w[0x14] = (uint8_t)(2 * w[0x1e] + w[0x14]);
    }
    w[0x12] = y;
    mg_hw_wram_seek(0x971f);
    w[0x16] = w[0x18] = w[0x1a];
    x = kind == 4 ? 0xfc : 0xfe;
    if(kind == 6 || kind == 7) w[0x22] = w[0x26] = 0;
    if(kind == 1) w[0x26] = w[0x961a] = (uint8_t)(w[0x961a] + 2);
    y = 0;
    do{
        if(kind == 1){
            w[0x26] += 4;
            w[0x18] = w[0x16] = mg_c1_turn_sine(w, rom, w[0x26]);
            w[0x18] += w[0x1a];
            w[0x16] += w[0x1a];
        }
        x = cut_line(w, kind, x, half[y]);
    }while(++y != w[0x12]);
    half[y--] = 0;
    w[0x12] = half[y] - 1;
    do{
        if(half[y] != w[0x9e1e + y]) x = cut_line(w, kind, x, w[0x12]);
        w[0x12]--;
    }while(--y);
    if(kind == 3) for(i = 0; i < 0x100; i += 2) wr16(w + 0x961f + i, rd16(w + 0x971f));
    if(kind == 8) cut_wave(w, rom, 8, 0x10, 4);
    if(kind == 5) cut_wave(w, rom, 4, 0x0a, 8);
    if(kind == 2) cut_wave(w, rom, 8, 0x20, 4);
    mg_c1_cut_place(w);
}
/* Um lado do triangulo: `right` 0 grava a borda esquerda de cada linha, 1 a direita. */
static void cut_edge(uint8_t *w, unsigned from, unsigned to, unsigned right){
    unsigned y, v;
    memmove(w + 0x614c, w + from, 2);
    memmove(w + 0x614e, w + to, 2);
    mg_c1_points_between(w);
    w[0x1e] = w[from];
    w[0x20] = w[from + 1];
    wr16(w + 0x10, w[0x6154]);
    wr16(w + 0x14, w[0x10] & 0x80 ? 0xf7 : 8);
    w[0x1f] = 0;
    y = 2 * w[0x20];
    add16(w + 0x10, 0u - 0x80);
    memmove(w + 0x22, w + 0x6152, 2);
    memmove(w + 0x24, w + 0x6152, 2);
    if(!w[0x23]) return;
    do{
        while(w[0x24] >= w[0x23]){ w[0x24] -= w[0x23]; if(w[0x6150] & 0x80) w[0x1e]--; else w[0x1e]++; }
        w[0x24] += w[0x22];
        v = (rd16(w + 0x1e) + rd16(w + 0x10)) & 0xffff;
        if(v < 9 || v >= 0xf8) v = rd16(w + 0x14);
        wr16(w + 0x12, v);
        if(right) w[0x9620 + y] = (uint8_t)(v == w[0x961f + y] ? v - 1 : v);
        else w[0x961f + y] = (uint8_t)(v == w[0x9620 + y] ? v + 1 : v);
        y += 2;
    }while(--w[0x25]);
}
/* Triangulo com os cantos em $615B, $615D e $615F. */
void mg_c1_cut_triangle(uint8_t *w){
    unsigned a = 0x615b, b = 0x615d, c = 0x615f, top, left, right, t;
    mg_c1_cut_clear(w);
    if(w[a + 1] > w[b + 1]){
        if(w[c + 1] > w[b + 1]){ top = b; left = c; right = a; }
        else{ top = c; left = a; right = b; }
    }else if(w[a + 1] > w[c + 1]){ top = c; left = a; right = b; }
    else{ top = a; left = b; right = c; }
    memmove(w + 0x6161, w + top, 2);
    if(w[left] > w[right]){ t = left; left = right; right = t; }
    memmove(w + 0x6163, w + left, 2);
    memmove(w + 0x6165, w + right, 2);
    cut_edge(w, 0x6161, 0x6163, 0);
    cut_edge(w, 0x6161, 0x6165, 1);
    if(w[0x6164] > w[0x6166]) cut_edge(w, 0x6165, 0x6163, 1);
    else cut_edge(w, 0x6163, 0x6165, 0);
    w[0x9615] = w[0x6155];
    mg_c1_cut_place(w);
}

/* ---- comandos: salto no roteiro ---- */
void mg_c1_piece_sound(uint8_t *w, const uint8_t *rom){
    unsigned v = order(w, rom, 0);
    w[0x10] = *piece(w, END_X);
    mg_c1_sound_ask(w, (uint8_t)(v ? v : w[0xe9e7]));
}
void mg_c1_piece_pose(uint8_t *w, const uint8_t *rom){
    unsigned who = order(w, rom, 2);
    int all = who & 0x80;
    if(!all) who = *piece(w, order(w, rom, 1) ? TO : FROM);
    if(all || !(who & 0x80)) w[0x64cc + (who & 3)] = (uint8_t)order(w, rom, 0);
    skip(w, 2);
}
void mg_c1_piece_go(uint8_t *w, const uint8_t *rom){ go_to(w, rom); }
void mg_c1_piece_go_mirror(uint8_t *w, const uint8_t *rom){ go_nth(w, rom, w[0x64ba] ? 1 : 0); }
void mg_c1_piece_wait_line(uint8_t *w, const uint8_t *rom){ (void)w; (void)rom; }  /* so espera a tela chegar a uma linha */
static void go_by(uint8_t *w, const uint8_t *rom, unsigned who){ go_nth(w, rom, who & 0x80 ? 4 : who & 3); }
void mg_c1_piece_go_from(uint8_t *w, const uint8_t *rom){ go_by(w, rom, *piece(w, FROM)); }
void mg_c1_piece_go_to(uint8_t *w, const uint8_t *rom){ go_by(w, rom, *piece(w, TO)); }
void mg_c1_piece_go_frame(uint8_t *w, const uint8_t *rom){ go_nth(w, rom, *piece(w, FRAME)); }
void mg_c1_piece_go_count(uint8_t *w, const uint8_t *rom){ go_nth(w, rom, w[0x60ae]); w[0x60ae]++; }
void mg_c1_piece_skip_absent(uint8_t *w, const uint8_t *rom){
    unsigned who = *piece(w, FROM);
    if(!(who & 0x80) && !w[0x61ae + who]) return;
    wr16(w + 0x22, order(w, rom, 0));
    skip(w, rd16(w + 0x22));
}
void mg_c1_piece_return(uint8_t *w, const uint8_t *rom){ (void)rom; wr16(w + 0x5b, rd16(piece(w, MARK)) + 1); }
void mg_c1_piece_call(uint8_t *w, const uint8_t *rom){ memmove(piece(w, MARK), w + 0x5b, 2); go_to(w, rom); }
static void loop_start(uint8_t *w, unsigned turns){ memmove(piece(w, LOOP), w + 0x5b, 2); *piece(w, TURNS) = (uint8_t)turns; }
void mg_c1_piece_loop(uint8_t *w, const uint8_t *rom){ loop_start(w, order(w, rom, 0)); }
void mg_c1_piece_loop_targets(uint8_t *w, const uint8_t *rom){ (void)rom; loop_start(w, w[0x6084]); *piece(w, ART) = 0; }
void mg_c1_piece_loop_art(uint8_t *w, const uint8_t *rom){ loop_start(w, order(w, rom, 0)); *piece(w, ART) = 0; }
/* Volta enquanto houver outra peca viva. */
void mg_c1_piece_loop_alive(uint8_t *w, const uint8_t *rom){
    unsigned x;
    (void)rom;
    w[0x22] = 0;
    for(x = 0; x < 0x510; x += 0x10) w[0x22] |= w[ACTIVE + x];
    if(w[0x22]) memmove(w + 0x5b, piece(w, LOOP), 2);
    else again(w);
}
void mg_c1_piece_loop_end(uint8_t *w, const uint8_t *rom){
    (void)rom;
    if(!*piece(w, TURNS)){ again(w); return; }
    memmove(w + 0x5b, piece(w, LOOP), 2);
    --*piece(w, TURNS);
}
void mg_c1_piece_loop_end_art(uint8_t *w, const uint8_t *rom){
    unsigned more = *piece(w, TURNS);
    mg_c1_piece_loop_end(w, rom);
    if(more) ++*piece(w, ART); else *piece(w, ART) = 0;
}

/* ---- comandos: aparencia ---- */
void mg_c1_piece_layer(uint8_t *w, const uint8_t *rom){ uint8_t *p = piece(w, LAYER); *p = (uint8_t)((*p & 0xfc) | order(w, rom, 0)); *piece(w, ART) = 0; }
void mg_c1_piece_layer_bits(uint8_t *w, const uint8_t *rom){ uint8_t *p = piece(w, LAYER); *p = (uint8_t)((*p & 0xcf) | order(w, rom, 0)); }
void mg_c1_piece_priority(uint8_t *w, const uint8_t *rom){ *piece(w, PRIORITY) = (uint8_t)order(w, rom, 0); }
void mg_c1_piece_wait(uint8_t *w, const uint8_t *rom){ *piece(w, WAIT) = (uint8_t)order(w, rom, 0); }
void mg_c1_piece_flip(uint8_t *w, const uint8_t *rom){ w[0x10] = (uint8_t)order(w, rom, 0); *piece(w, FLIP) ^= w[0x10]; }
void mg_c1_piece_flip_side(uint8_t *w, const uint8_t *rom){
    unsigned who = *piece(w, TO);
    if(!(who & 0x80)){ w[0x10] = (uint8_t)order(w, rom, w[0x7b10 + who] & 1); *piece(w, FLIP) ^= w[0x10]; }
    skip(w, 1);
}
void mg_c1_piece_flip_target(uint8_t *w, const uint8_t *rom){
    unsigned who = *piece(w, TO);
    (void)rom;
    *piece(w, FLIP) = (uint8_t)(bits_side(w, who & 0x80 ? 0x80 | (who & 0xf) : who) << 6 & 0x40);
    again(w);
}
void mg_c1_piece_still(uint8_t *w, const uint8_t *rom){ unsigned who = *piece(w, TO); if(!(who & 0x80)) w[0x9b] = (uint8_t)order(w, rom, w[0x7b10 + who] & 1); }
void mg_c1_piece_hide(uint8_t *w, const uint8_t *rom){ *piece(w, HIDDEN) = order(w, rom, 0) & 1; }
static void hide_side(uint8_t *w, const uint8_t *rom, unsigned side){
    unsigned v = order(w, rom, 0);
    w[0x10] = v & 1;
    *piece(w, HIDDEN) = (uint8_t)(v & 0x80 ? v : v & 0x40 ? 0 : (side & 1) ^ w[0x10]);
}
void mg_c1_piece_hide_from(uint8_t *w, const uint8_t *rom){ unsigned who = *piece(w, FROM); if(!(who & 0x80)) hide_side(w, rom, w[0x7b10 + who] ^ *piece(w, SIDE)); }
void mg_c1_piece_hide_to(uint8_t *w, const uint8_t *rom){ unsigned who = *piece(w, TO); if(!(who & 0x80)) hide_side(w, rom, w[0x7b10 + who]); }
void mg_c1_piece_art(uint8_t *w, const uint8_t *rom){                         /* troca de quadro a cada tantos passos */
    if(!--*piece(w, ART_WAIT)){
        *piece(w, ART_WAIT) = (uint8_t)order(w, rom, 0);
        w[0x22] = order(w, rom, 1) & 0xf;
        if(++*piece(w, ART) == w[0x22]) *piece(w, ART) = (uint8_t)(order(w, rom, 1) >> 4);
    }
    skip(w, 1);
}

/* ---- comandos: os dois lados da luta ---- */
static void seen_foe(uint8_t *w, const uint8_t *rom, unsigned who, unsigned on){
    w[0x10] = (uint8_t)mg_c1_bit(rom, ((who & 0xf) - 4) & 0xff);
    if(on) w[0x61ab] |= w[0x10]; else w[0x61ab] &= w[0x10] ^= 0xff;
}
static void seen_ally(uint8_t *w, const uint8_t *rom, unsigned who, unsigned on){
    w[0x10] = (uint8_t)mg_c1_bit(rom, who & 3);
    if(on) w[0x61ac] |= w[0x10]; else w[0x61ac] &= w[0x10] ^= 0xff;
}
void mg_c1_piece_show_target(uint8_t *w, const uint8_t *rom){
    unsigned v = order(w, rom, 0), who = *piece(w, TO);
    mg_c1_piece_ally(w);
    if(!((v ^ who) & 0x80)){ if(v & 0x80) seen_foe(w, rom, who, v & 1); else seen_ally(w, rom, who, v & 1); }
}
void mg_c1_piece_show_actor(uint8_t *w, const uint8_t *rom){
    unsigned v = order(w, rom, 0), who = *piece(w, FROM), y = mg_c1_piece_ally(w);
    if((v ^ who) & 0x80) return;
    if(v & 0x80){ seen_foe(w, rom, who, v & 1); return; }
    seen_ally(w, rom, who, v & 1);
    w[0x2ec0 + y] = (uint8_t)(v & 1 ? w[0x2ec0 + y] & 0xdf : w[0x2ec0 + y] | 0x20);
}
void mg_c1_piece_target_priority(uint8_t *w, const uint8_t *rom){
    unsigned who = *piece(w, TO);
    uint8_t *p = who & 0x80 ? w + 0x80dc + foe_of(who & 0x7f) : w + 0x61bd + (who << 5 & 0xff);
    *p = (uint8_t)((*p & 0xcf) | order(w, rom, 0));
}
void mg_c1_piece_all_priority(uint8_t *w, const uint8_t *rom){
    unsigned i, v = order(w, rom, 0);
    mg_c1_allies_priority(w, (uint8_t)v);
    for(i = 0; i < 12; i += 2) w[0x80dc + i] = (uint8_t)(v | 1);
}
void mg_c1_piece_ally_priority(uint8_t *w, const uint8_t *rom){ w[0x61bd + mg_c1_piece_ally(w)] = (uint8_t)order(w, rom, 0); }
void mg_c1_piece_ally_shade(uint8_t *w, const uint8_t *rom){ w[0x61d0 + mg_c1_piece_ally(w)] = (uint8_t)order(w, rom, 0); }
void mg_c1_piece_ally_side(uint8_t *w, const uint8_t *rom){ w[0x61c0 + mg_c1_piece_ally(w)] = (uint8_t)order(w, rom, 0); }
static void ally_pose_side(uint8_t *w, const uint8_t *rom, unsigned who){
    if(!(who & 0x80)){
        w[0x10] = (uint8_t)who;
        w[0x12] = (uint8_t)order(w, rom, (w[0x7b10 + who] ^ *piece(w, SIDE)) & 1);
        w[0x7bad] = who & 3;
        w[0x61c1 + 32 * (who & 3)] = w[0x12];
    }
    skip(w, 1);
}
void mg_c1_piece_target_pose(uint8_t *w, const uint8_t *rom){ ally_pose_side(w, rom, *piece(w, TO)); }
void mg_c1_piece_ally_pose(uint8_t *w, const uint8_t *rom){ ally_pose_side(w, rom, *piece(w, FROM)); }
void mg_c1_piece_foe_flip(uint8_t *w, const uint8_t *rom){
    unsigned who = *piece(w, TO), y = foe_of(who & 0xf);
    if(who & 0x80) w[0x80f3 + y] = (uint8_t)(w[0x80f3 + y] ^ order(w, rom, 0) ^ w[0x617e + y]);
}
void mg_c1_trail_clear(uint8_t *w){ memset(w + 0x62d6, 0, 0x40); }
void mg_c1_piece_trail(uint8_t *w, const uint8_t *rom){                       /* rastro de quem corre */
    unsigned who = *piece(w, FROM), v = order(w, rom, 0);
    if(who & 0x80) return;
    w[0x62d3] = (uint8_t)who;
    w[0x62d5] = v & 0x7f;
    w[0x62d4] = v & 0x80;
    if(!w[0x62d4]) mg_c1_trail_clear(w);
}
void mg_c1_piece_order(uint8_t *w, const uint8_t *rom){ w[0x62d2] = (uint8_t)order(w, rom, 0); }

/* ---- comandos: andar ---- */
/* $12 = rumo nos 3 bits do alto; $10 = quantos pontos. */
static const signed char STEP_X[8] = {-1, 0, 1, -1, 1, -1, 0, 1}, STEP_Y[8] = {1, 1, 1, 0, 0, -1, -1, -1};
static unsigned step_x(uint8_t *w){ int n = STEP_X[w[0x12] >> 5]; return (unsigned)(*piece(w, FLIP) ? -n : n) * rd16(w + 0x10); }
static unsigned step_y(const uint8_t *w){ return (unsigned)STEP_Y[w[0x12] >> 5] * rd16(w + 0x10); }
void mg_c1_piece_step(uint8_t *w){ add16(piece(w, AT_X), step_x(w)); add16(piece(w, AT_Y), step_y(w)); }
static void figure_step(uint8_t *w, unsigned who, unsigned field){           /* anda a figura e o ponto dela na peca */
    unsigned x = step_x(w), y = step_y(w), at;
    wr16(w + 0x64dc, field);
    if(who & 0x80){ at = foe_of(who & 0x7f); add16(w + 0x80c3 + at, x); add16(w + 0x80cf + at, y); }
    else{ at = who << 5 & 0xff; add16(w + 0x61d4 + at, x); add16(w + 0x61c7 + at, y); }
    add16(piece(w, START_X + field), x);
    add16(piece(w, START_Y + field), w[0x12] >> 5 == (*piece(w, FLIP) ? 5 : 7) ? 0u - y : y);     /* para cima e a direita o original desce este ponto */
}
void mg_c1_actor_step(uint8_t *w){ figure_step(w, *piece(w, FROM), 0); }
static void step_order(uint8_t *w, const uint8_t *rom){ unsigned v = order(w, rom, 0); w[0x12] = (uint8_t)v; wr16(w + 0x10, (v & 0x1f) + 1); }
void mg_c1_piece_move(uint8_t *w, const uint8_t *rom){ step_order(w, rom); mg_c1_piece_step(w); }
void mg_c1_piece_move_from(uint8_t *w, const uint8_t *rom){ unsigned who = *piece(w, FROM); if(!(who & 0x80) && !((w[0x7b10 + who] ^ *piece(w, SIDE)) & 1)) mg_c1_piece_move(w, rom); }
void mg_c1_piece_move_to(uint8_t *w, const uint8_t *rom){ unsigned who = *piece(w, TO); if(!(who & 0x80) && !(w[0x7b10 + who] & 1)) mg_c1_piece_move(w, rom); }
void mg_c1_piece_move_actor(uint8_t *w, const uint8_t *rom){ step_order(w, rom); mg_c1_actor_step(w); }
void mg_c1_piece_move_target(uint8_t *w, const uint8_t *rom){ step_order(w, rom); figure_step(w, *piece(w, TO), 4); }
/* Quem anda atras da fila acerta o lugar antes do golpe. */
void mg_c1_piece_move_row(uint8_t *w, const uint8_t *rom){
    unsigned who = *piece(w, FROM), first = !(w[0x7af6] & 0x70), v = order(w, rom, 0);
    if(who & 0x80 || w[0x61ae + who] != 1) return;
    if(!w[0x64ba]){
        wr16(w + 0x10, rom[C1(0xf7a3) + v]);
        w[0x12] = rom[C1(0xf7ab) + v];
        if(first) mg_c1_actor_step(w);
        mg_c1_piece_step(w);
        wr16(w + 0x10, 3);
    }else wr16(w + 0x10, 1);
    w[0x12] = 0x60;
    if(first) mg_c1_actor_step(w);
    mg_c1_piece_step(w);
}
void mg_c1_piece_end_set(uint8_t *w, const uint8_t *rom){
    unsigned v = order(w, rom, 0);
    wr16(piece(w, END_X), *piece(w, FLIP) ? v ^ 0xff : v);
    skip(w, 1);
    wr16(piece(w, END_Y), order(w, rom, 0));
}
void mg_c1_piece_at_start(uint8_t *w, const uint8_t *rom){ (void)rom; memmove(piece(w, AT_X), piece(w, START_X), 4); again(w); }
void mg_c1_piece_start_other(uint8_t *w, const uint8_t *rom){                /* parte de onde esta outra peca */
    const uint8_t *from = w + START_X + rd16(rom + C2(0xce8b) + (*piece(w, FROM) << 1 & 0xff));
    memmove(piece(w, START_X), from, 4);
    memmove(piece(w, AT_X), piece(w, START_X), 4);
    again(w);
}
void mg_c1_piece_shake(uint8_t *w, const uint8_t *rom){
    unsigned v;
    w[0x10] = (uint8_t)mg_c1_random(w, rom);
    w[0x12] = (uint8_t)mg_c1_random(w, rom);
    v = w[0x10] & order(w, rom, 0);
    wr16(piece(w, MOVE_X), *piece(w, FLIP) ? 0u - v : v);
    wr16(piece(w, MOVE_Y), w[0x12] & order(w, rom, 1));
    skip(w, 1);
}
static void orbit(uint8_t *w, const uint8_t *rom, unsigned flat){
    w[0x1a] = (uint8_t)flat;
    w[0x24] = *piece(w, RADIUS);
    mg_c1_wave(w, rom, *piece(w, ANGLE));
    if(*piece(w, FLIP)) wr16(w + 0x22, ~rd16(w + 0x22));
    memmove(piece(w, MOVE_X), w + 0x22, 2);
    if(flat) w[0x24] >>= 1;
    mg_c1_wave(w, rom, (uint8_t)(*piece(w, ANGLE) + 0x40));
    memmove(piece(w, MOVE_Y), w + 0x22, 2);
    *piece(w, RADIUS) += order(w, rom, 0);
    *piece(w, ANGLE) += order(w, rom, 1);
    skip(w, 1);
}
void mg_c1_piece_orbit(uint8_t *w, const uint8_t *rom){ orbit(w, rom, 0); }
void mg_c1_piece_orbit_flat(uint8_t *w, const uint8_t *rom){ orbit(w, rom, 1); }
void mg_c1_piece_sway(uint8_t *w, const uint8_t *rom){
    w[0x24] = (uint8_t)order(w, rom, 0);
    mg_c1_wave(w, rom, *piece(w, ANGLE));
    memmove(piece(w, MOVE_X), w + 0x22, 2);
    mg_c1_wave(w, rom, *piece(w, RADIUS));
    memmove(piece(w, MOVE_Y), w + 0x22, 2);
    *piece(w, ANGLE) += 4;
    *piece(w, RADIUS) += 6;
}
/* Persegue o ponto final, virando aos poucos, ate chegar perto. */
void mg_c1_piece_chase(uint8_t *w, const uint8_t *rom){
    unsigned v = rd16(piece(w, AT_X));
    wr16(w + 0x22, v & 0x100 ? 0xff : v);
    v = rd16(piece(w, AT_Y));
    wr16(w + 0x24, v & 0x100 ? 0xff : v);
    w[0x7d] = w[0x22];
    w[0x7e] = w[0x24];
    w[0x7f] = *piece(w, END_X);
    w[0x80] = *piece(w, END_Y);
    mg_c1_aim(w, rom);
    turn_to(w, 7);
    w[0x24] = (uint8_t)(order(w, rom, 0) + 4);
    if(w[0x86] < w[0x24]){ skip(w, 1); return; }
    wr16(w + 0x24, order(w, rom, 0));
    mg_c1_polar(w, rom, (uint8_t)(*piece(w, AIM) + 0x40));
    add16(piece(w, AT_X), rd16(w + 0x28));
    mg_c1_polar(w, rom, *piece(w, AIM));
    add16(piece(w, AT_Y), rd16(w + 0x28));
    repeat_from(w, rom);
}
void mg_c1_piece_chase_ally(uint8_t *w, const uint8_t *rom){
    unsigned x, v;
    mg_c1_ally_aim(w, rom);
    turn_to(w, 3);
    x = rd16(w + 0x7af8);
    w[0x24] = (uint8_t)(order(w, rom, 0) + 4);
    if(w[0x86] < w[0x24]){ skip(w, 1); return; }
    wr16(w + 0x24, order(w, rom, 0));
    mg_c1_polar(w, rom, (uint8_t)(*piece(w, AIM) + 0x40));
    add16(w + 0x61c5 + x, rd16(w + 0x28));
    v = (rd16(w + 0x61c5 + x) + rd16(w + 0x61b7 + x) + rd16(w + 0x61d4 + x)) & 0x1ff;
    if(v < 0x10 || v >= 0xf0) w[0x60af] = 0xff;
    mg_c1_polar(w, rom, *piece(w, AIM));
    add16(w + 0x61c7 + x, rd16(w + 0x28));
    v = (rd16(w + 0x61c7 + x) + rd16(w + 0x61b9 + x)) & 0x1ff;
    wr16(w + 0x28, v);
    if(v < 0x10 || v >= 0xf0) w[0x60af] = 0xff;
    repeat_from(w, rom);
}
/* O pulo do inimigo: anda na linha e sobe em arco; `away` = voltando. */
static void foe_jump(uint8_t *w, const uint8_t *rom, int away){
    unsigned y = foe_of(*piece(w, FROM) & 0x7f);
    wr16(w + 0x7af8, y);
    wr16(w + 0x26, order(w, rom, 0));
    memmove(w + 0x10, w + 0x80ab + y, 2);
    memmove(w + 0x12, w + 0x80b7 + y, 2);
    line_walk(w, away);
    memmove(w + 0x80ab + y, w + 0x10, 2);
    wr16(w + 0x80c3 + y, rd16(w + 0x10) + rd16(piece(w, KEEP_X)));
    memmove(w + 0x80b7 + y, w + 0x12, 2);
    wr16(w + 0x80cf + y, rd16(w + 0x12) + rd16(piece(w, KEEP_Y)));
    wr16(w + 0x22, *piece(w, LEFT));
    jump_height(w, rom, *piece(w, RADIUS), 0x20);
    memmove(w + 0x14, w + 0x80cf + y, 2);
}
void mg_c1_foe_jump_away(uint8_t *w, const uint8_t *rom){ foe_jump(w, rom, 1); }
void mg_c1_foe_jump_toward(uint8_t *w, const uint8_t *rom){ foe_jump(w, rom, 0); }
static unsigned steps_over(uint8_t *w, const uint8_t *rom){                   /* gasta os passos; 1 = acabou */
    wr16(w + 0x26, order(w, rom, 0));
    add16(piece(w, LEFT), 0u - rd16(w + 0x26));
    return rd16(piece(w, LEFT)) >> 15;
}
void mg_c1_piece_foe_back(uint8_t *w, const uint8_t *rom){
    unsigned y;
    foe_jump(w, rom, 1);
    y = rd16(w + 0x7af8);
    if(steps_over(w, rom)){
        memmove(w + 0x80c3 + y, piece(w, KEEP_X), 2);
        memmove(w + 0x80cf + y, piece(w, KEEP_Y), 2);
        skip(w, 1);
    }else{ wr16(w + 0x80cf + y, rd16(w + 0x14) + rd16(w + 0x28)); repeat_from(w, rom); }
}
void mg_c1_piece_foe_jump(uint8_t *w, const uint8_t *rom){
    unsigned y;
    foe_jump(w, rom, 0);
    y = rd16(w + 0x7af8);
    if(steps_over(w, rom)){
        memmove(w + 0x80cf + y, w + 0x14, 2);
        wr16(piece(w, LEFT), *piece(w, RADIUS));
        skip(w, 1);
    }else{ wr16(w + 0x80cf + y, rd16(w + 0x14) + rd16(w + 0x28)); repeat_from(w, rom); }
}
/* O pulo do personagem. Com $EBFA ligado a peca nao acompanha. */
static void ally_jump(uint8_t *w, const uint8_t *rom, int away){
    unsigned y = mg_c1_piece_ally(w);
    wr16(w + 0x26, order(w, rom, 0));
    memmove(w + 0x10, w + 0x61c5 + y, 4);
    line_walk(w, away);
    memmove(w + 0x61c5 + y, w + 0x10, 4);
    if(!w[0xebfa]) memmove(piece(w, MOVE_X), w + 0x10, 4);
    wr16(w + 0x22, *piece(w, LEFT));
    jump_height(w, rom, *piece(w, RADIUS), order(w, rom, 2));
    if(!w[0xebfa]) add16(piece(w, MOVE_Y), rd16(w + 0x28));
    memmove(w + 0x61d2 + y, w + 0x28, 2);
}
void mg_c1_ally_jump_away(uint8_t *w, const uint8_t *rom){ ally_jump(w, rom, 1); }
void mg_c1_ally_jump_toward(uint8_t *w, const uint8_t *rom){ ally_jump(w, rom, 0); }
void mg_c1_piece_ally_jump(uint8_t *w, const uint8_t *rom){
    unsigned y;
    ally_jump(w, rom, 0);
    y = rd16(w + 0x7af8);
    if(!steps_over(w, rom)){ repeat_from(w, rom); return; }
    if(!w[0xebfa]) memmove(piece(w, MOVE_Y), w + 0x61c7 + y, 2);
    wr16(piece(w, LEFT), *piece(w, RADIUS));
    wr16(w + 0x61d2 + y, 0);
    skip(w, 2);
}
void mg_c1_piece_ally_back(uint8_t *w, const uint8_t *rom){
    unsigned y;
    ally_jump(w, rom, 1);
    y = rd16(w + 0x7af8);
    if(!steps_over(w, rom)){ repeat_from(w, rom); return; }
    wr16(piece(w, MOVE_Y), 0);
    wr16(w + 0x61d2 + y, 0);
    memset(w + 0x61c5 + y, 0, 4);
    skip(w, 2);
}
void mg_c1_piece_line(uint8_t *w, const uint8_t *rom){ (void)rom; mg_c1_line_ends(w); line_setup(w); }
void mg_c1_piece_line_own(uint8_t *w, const uint8_t *rom){
    (void)rom;
    w[0x614c] = *piece(w, START_X);
    w[0x614d] = *piece(w, START_Y);
    w[0x614e] = *piece(w, END_X);
    w[0x614f] = (uint8_t)(*piece(w, END_Y) - (w[0x64ba] ? 0x18 : 0));
    line_setup(w);
}
/* Vai do comeco ao fim pelo rumo, com um passo de cada vez. */
void mg_c1_piece_along(uint8_t *w, const uint8_t *rom){
    memmove(w + 0x24, piece(w, RADIUS), 2);
    mg_c1_polar(w, rom, (uint8_t)(*piece(w, AIM) + 0x40));
    memmove(piece(w, MOVE_X), w + 0x28, 2);
    mg_c1_polar(w, rom, *piece(w, AIM));
    memmove(piece(w, MOVE_Y), w + 0x28, 2);
}
void mg_c1_piece_ally_along(uint8_t *w, const uint8_t *rom){
    unsigned y;
    memmove(w + 0x24, piece(w, RADIUS), 2);
    mg_c1_polar(w, rom, (uint8_t)(*piece(w, AIM) + 0x40));
    y = mg_c1_piece_ally(w);
    memmove(w + 0x61c5 + y, w + 0x28, 2);
    memmove(piece(w, MOVE_X), w + 0x28, 2);
    mg_c1_polar(w, rom, *piece(w, AIM));
    memmove(w + 0x61c7 + y, w + 0x28, 2);
    memmove(piece(w, MOVE_Y), w + 0x28, 2);
    wr16(w + 0x22, *piece(w, RADIUS));
    jump_height(w, rom, *piece(w, FAR_Y) ? 0xff : *piece(w, FAR), 0x20);
    memmove(w + 0x61d2 + y, w + 0x28, 2);
}
static void aim_keep(uint8_t *w, const uint8_t *rom){
    mg_c1_aim(w, rom);
    *piece(w, LEFT) = w[0x88];
    *piece(w, AIM) = w[0x85];
    memmove(piece(w, FAR), w + 0x86, 2);
    wr16(piece(w, RADIUS), 0);
}
void mg_c1_piece_ends_near(uint8_t *w){
    w[0x7d] = whole_or_edge(rd16(piece(w, START_X)));
    w[0x7e] = whole_or_edge(rd16(piece(w, START_Y)));
    w[0x7f] = whole_or_edge(rd16(piece(w, END_X)));
    w[0x80] = whole_or_edge(rd16(piece(w, END_Y)));
}
void mg_c1_piece_aim(uint8_t *w, const uint8_t *rom){ mg_c1_piece_ends_near(w); aim_keep(w, rom); again(w); }
void mg_c1_piece_aim_back(uint8_t *w, const uint8_t *rom){
    w[0x7f] = *piece(w, START_X);
    w[0x80] = *piece(w, START_Y);
    w[0x7d] = *piece(w, END_X);
    w[0x7e] = *piece(w, END_Y);
    aim_keep(w, rom);
    again(w);
}
static uint8_t on_screen(unsigned v){                                        /* passou da borda? fica nela */
    if(v & 0x100) return (uint8_t)((v & 0xff) > 0xf8 ? v : 0xf8);
    return (uint8_t)(v < 0xf8 ? v : 0xf8);
}
/* $12 mais o desvio com sinal $10, sem sair da tela. */
unsigned mg_c1_point_near(uint8_t *w){
    unsigned v = (w[0x12] + (w[0x10] & 0x80 ? w[0x10] - 0x100u : w[0x10])) & 0x1ff;
    w[0x14] = (uint8_t)v;
    return on_screen(v);
}
static uint8_t point_random(uint8_t *w, const uint8_t *rom, unsigned size, unsigned field){
    unsigned n = mg_c1_random(w, rom), a = (*piece(w, size) >> 1) * 4 & 0xff;
    w[0x10] = (uint8_t)((n * (2 * a & 0xff) >> 8) - a);
    w[0x12] = *piece(w, field);
    return (uint8_t)mg_c1_point_near(w);
}
void mg_c1_piece_aim_random(uint8_t *w, const uint8_t *rom){                  /* mira um ponto qualquer do alvo */
    w[0x7d] = *piece(w, START_X);
    w[0x7e] = *piece(w, START_Y);
    w[0x7f] = point_random(w, rom, WIDE, END_X);
    w[0x80] = point_random(w, rom, TALL, END_Y);
    mg_c1_aim(w, rom);
    *piece(w, AIM) = w[0x85];
    memmove(piece(w, FAR), w + 0x86, 2);
    again(w);
    wr16(piece(w, RADIUS), 0);
}
void mg_c1_piece_along_at(uint8_t *w, const uint8_t *rom){ wr16(piece(w, RADIUS), order(w, rom, 0)); mg_c1_piece_along(w, rom); }
void mg_c1_piece_along_go(uint8_t *w, const uint8_t *rom){
    *piece(w, ANGLE) = (uint8_t)order(w, rom, 0);
    mg_c1_piece_along(w, rom);
    wr16(w + 0x22, *piece(w, ANGLE));
    add16(piece(w, RADIUS), rd16(w + 0x22));
    if(rd16(piece(w, RADIUS)) >= rd16(piece(w, FAR))){ skip(w, 1); return; }
    wr16(w + 0x22, order(w, rom, 1));
    skip(w, rd16(w + 0x22) ? 0u - rd16(w + 0x22) : 1);
}
void mg_c1_piece_along_past(uint8_t *w, const uint8_t *rom){                  /* chega e segue, virando um pouco */
    *piece(w, ANGLE) = (uint8_t)order(w, rom, 0);
    mg_c1_piece_along(w, rom);
    wr16(w + 0x22, *piece(w, ANGLE));
    add16(piece(w, RADIUS), rd16(w + 0x22));
    if(rd16(piece(w, RADIUS)) < 0xf0){
        if(rd16(piece(w, RADIUS)) < rd16(piece(w, FAR))){ repeat_from(w, rom); return; }
        wr16(piece(w, FAR), 0xf0);
        wr16(piece(w, RADIUS), 0);
        add16(piece(w, AT_X), rd16(piece(w, MOVE_X)));
        add16(piece(w, AT_Y), rd16(piece(w, MOVE_Y)));
        memset(piece(w, MOVE_X), 0, 4);
        *piece(w, AIM) += 0x18;
    }
    skip(w, 1);
}
void mg_c1_piece_ally_go(uint8_t *w, const uint8_t *rom){
    mg_c1_piece_ally_along(w, rom);
    wr16(w + 0x22, order(w, rom, 0));
    if(rd16(piece(w, RADIUS)) >= rd16(piece(w, FAR))){ skip(w, 1); wr16(w + 0x61d2 + rd16(w + 0x7af8), 0); return; }
    add16(piece(w, RADIUS), rd16(w + 0x22));
    add16(piece(w, MOVE_Y), rd16(w + 0x28));
    repeat_from(w, rom);
}
void mg_c1_piece_ally_come(uint8_t *w, const uint8_t *rom){
    unsigned y;
    mg_c1_piece_ally_along(w, rom);
    y = rd16(w + 0x7af8);
    wr16(w + 0x22, order(w, rom, 0));
    add16(piece(w, RADIUS), 0u - rd16(w + 0x22));
    if(piece(w, RADIUS)[1] & 0x80){ skip(w, 1); memset(w + 0x61c5 + y, 0, 4); wr16(w + 0x61d2 + y, 0); return; }
    add16(piece(w, MOVE_Y), rd16(w + 0x28));
    repeat_from(w, rom);
}
/* Bumerangue: vai e volta pelo rumo, com barriga. */
void mg_c1_piece_boomerang_place(uint8_t *w, const uint8_t *rom){
    memmove(w + 0x24, piece(w, FAR), 2);
    mg_c1_polar(w, rom, *piece(w, ANGLE));
    memmove(piece(w, RADIUS), w + 0x28, 2);
    mg_c1_piece_along(w, rom);
    wr16(w + 0x24, 0x18);
    mg_c1_polar(w, rom, (uint8_t)((*piece(w, ANGLE) + 0x40) * 2 + 0x90));
    add16(piece(w, MOVE_Y), rd16(w + 0x28));
}
void mg_c1_piece_boomerang(uint8_t *w, const uint8_t *rom){
    unsigned a;
    mg_c1_piece_boomerang_place(w, rom);
    w[0x22] = *piece(w, LEFT) >> 7;
    a = *piece(w, ANGLE) = (uint8_t)(*piece(w, ANGLE) + 3 - w[0x22]);
    if(a >= 0x80){ skip(w, 1); return; }
    if(a >= 0x40) *piece(w, HIDDEN) = 1;
    repeat_from(w, rom);
}
void mg_c1_piece_boomerang_aim(uint8_t *w, const uint8_t *rom){
    unsigned v;
    w[0x22] = (uint8_t)(*piece(w, WIDE) * 4);
    w[0x7d] = *piece(w, START_X);
    w[0x7e] = *piece(w, START_Y);
    w[0x7f] = *piece(w, END_X);
    w[0x80] = *piece(w, END_Y);
    v = w[0x7f] + w[0x22];
    if(w[0x7f] < w[0x7d]) v = w[0x7f] - (unsigned)w[0x22];
    else if(v > 0xff) v = 0xf8;
    w[0x7f] = (uint8_t)v;
    aim_keep(w, rom);
    *piece(w, ANGLE) = (uint8_t)order(w, rom, 0);
    mg_c1_piece_boomerang_place(w, rom);
}
/* O personagem gira em volta de um ponto; o raio muda ate o limite em $6A3C. */
void mg_c1_piece_ally_orbit(uint8_t *w, const uint8_t *rom){
    unsigned y = *piece(w, FROM), a;
    w[0x10] = w[0x7b10 + y] ? 0xff : 0;
    wr16(w + 0x24, piece(w, AT_X)[1]);
    mg_c1_polar(w, rom, (uint8_t)(*piece(w, AT_X) + 0x40));
    y = mg_c1_piece_ally(w);
    wr16(w + 0x61c5 + y, rd16(piece(w, MOVE_X)) + rd16(w + 0x28));
    wr16(w + 0x24, rd16(w + 0x24) >> 1);
    mg_c1_polar(w, rom, *piece(w, AT_X));
    wr16(w + 0x61c7 + y, rd16(piece(w, MOVE_Y)) + rd16(w + 0x28));
    wr16(w + 0x24, order(w, rom, 2));
    wr16(w + 0x22, order16(w, rom));
    skip(w, 2);
    a = (piece(w, AT_X)[1] + w[0x22]) & 0xff;
    if(a & 0x80) a = 0;
    if(a >= *piece(w, AT_Y)){ skip(w, rd16(w + 0x24)); a = *piece(w, AT_Y); }
    piece(w, AT_X)[1] = (uint8_t)a;
    *piece(w, AT_X) = (uint8_t)(*piece(w, AT_X) + (w[0x10] ? w[0x23] : 0u - w[0x23]));
}
/* A espiral de fundo: a peca gira e as linhas da tela acompanham. */
void mg_c1_piece_spiral(uint8_t *w, const uint8_t *rom){
    unsigned x;
    uint8_t a, y;
    wr16(w + 0x24, w[0x5f9d]);
    mg_c1_polar(w, rom, w[0x5f7d]);
    wr16(piece(w, MOVE_X), rd16(w + 0x28) + rd16(w + 0x5f9e));
    w[0x24] = w[0x5f8d];
    mg_c1_polar(w, rom, w[0x5f6d]);
    wr16(piece(w, MOVE_Y), rd16(w + 0x28) + rd16(w + 0x5f8e));
    wr16(w + 0x22, order16(w, rom));
    skip(w, 1);
    w[0x5f7d] += w[0x22];
    w[0x5f6d] += w[0x23];
    a = w[0x5f9d] + 1;
    w[0x5f9d] = a < 0x40 ? a : 0x40;
    w[0x5f8d] = w[0x5f9d] >> 1;
    y = (uint8_t)(w[0x5fa1] * 4);
    w[0x5fa1] += 2;
    for(x = 0; x < 0x100; x += 2, y += 2) memmove(w + 0x63b0 + x, w + 0x44f5 + y, 2);
}
void mg_c1_piece_middle(uint8_t *w, const uint8_t *rom){                      /* o meio do desenho do fundo segue a peca */
    unsigned v = order(w, rom, 0), x = rd16(piece(w, AT_X)) + rd16(piece(w, MOVE_X)), y = rd16(piece(w, AT_Y)) + rd16(piece(w, MOVE_Y));
    if(v & 0x80){ wr16(w + 0x7b1d, x); wr16(w + 0x7b16, x); wr16(w + 0x7b1f, y); wr16(w + 0x7b18, y); }
    if(v & 0x40){ wr16(w + 0x7b29, x); wr16(w + 0x7b22, x); wr16(w + 0x7b2b, y); wr16(w + 0x7b24, y); }
}

/* ---- comandos: a tela ---- */
void mg_c1_piece_release(uint8_t *w, const uint8_t *rom){
    unsigned v = order(w, rom, 0);
    if(v & 0x80) w[0x60ac] = 0;
    if(v & 0x40) w[0x60ad] = 0;
    if(v & 0x20) w[0x99] = 0;
}
void mg_c1_piece_mosaic(uint8_t *w, const uint8_t *rom){ unsigned v = order(w, rom, 0); if(v & 0x80) w[0x62c8] = v & 0xf; if(v & 0x40) w[0x62c9] = v & 0xf; }
void mg_c1_piece_blend(uint8_t *w, const uint8_t *rom){ w[0x8970] = (uint8_t)order(w, rom, 0); }
void mg_c1_piece_map_flip(uint8_t *w, const uint8_t *rom){ unsigned v = order(w, rom, 0); if(v & 0x80) w[0x60a7] = v & 0x20; if(v & 0x40) w[0x60a8] = v & 0x10; }
void mg_c1_piece_layers_on(uint8_t *w, const uint8_t *rom){ unsigned v = order(w, rom, 0); w[v & 0xc0 ? (v & 0xc0) == 0x40 ? 0x800d : 0x800e : 0x800c] = v & 0x3f; }
void mg_c1_piece_lines_shift(uint8_t *w, const uint8_t *rom){ wr16(w + 0x10, order16(w, rom)); mg_c1_lines_shift_all(w, (uint8_t)order(w, rom, 2)); skip(w, 2); }
void mg_c1_piece_quake(uint8_t *w, const uint8_t *rom){                       /* o cenario inteiro treme */
    unsigned y;
    w[0x10] = (uint8_t)order(w, rom, 0);
    w[0x12] = (uint8_t)order(w, rom, 1);
    if(*piece(w, FLIP)) w[0x10] = (uint8_t)(0u - w[0x10]);
    for(y = 0; y < 0x80; y += 4) memmove(w + 0x6330 + y, w + 0x10, 4);
    skip(w, 1);
}
/* ondas: tamanho, passo e lugar de cada camada e eixo em $6095-$60A6 */
static void wave_run(uint8_t *w, const uint8_t *rom, unsigned set, unsigned axis, unsigned to, unsigned shift){
    const uint8_t *from;
    unsigned i, y;
    w[0x24] = w[set + axis];
    w[0x14] = w[set + 4 + axis];
    w[0x16] = w[set + 2 + axis];
    wr16(w + 0x10, to);
    if(shift) wr16(w + 0x18, rd16(w + 0x7b22 + 2 * axis) - rd16(w + 0x7b29 + 2 * axis));
    wr16(w + 0x22, rd16(rom + C1(0xef24) + (w[0x24] & 0xe)));
    from = w + rd16(w + 0x22);
    y = 2 * w[0x16];
    for(i = 0; i < 0x20; i++, y += 2) wr16(w + to + 4 * i, rd16(from + (y & 0x3f)) + (shift ? rd16(w + 0x18) : 0));
    wr16(w + 0x12, 0);
    w[set + 2 + axis] += w[set + 4 + axis];
}
void mg_c1_piece_waves(uint8_t *w, const uint8_t *rom){
    static const unsigned TO[3] = {0x63b0, 0x6330, 0x4af5};
    unsigned i, v = order(w, rom, 0);
    for(i = 0; i < 3; i++){
        if(!(v & 4 >> i)) continue;
        if(v & 0x80) wave_run(w, rom, 0x6095 + 6 * i, 1, TO[i] + 2, i == 2);
        if(v & 0x40) wave_run(w, rom, 0x6095 + 6 * i, 0, TO[i], i == 2);
    }
}
void mg_c1_piece_waves_set(uint8_t *w, const uint8_t *rom){
    unsigned i, axis, a = order(w, rom, 0), b = order(w, rom, 1);
    for(i = 0; i < 3; i++) for(axis = 0; axis < 2; axis++) if(a & 0x80 >> i && b & 0x40 << axis){
        w[0x6095 + 6 * i + axis] = b & 0x3f;
        w[0x6099 + 6 * i + axis] = a & 0x1f;
    }
    skip(w, 1);
}
/* recorte em circulo: $9613 raio, $9614/$9615 centro, $9616-$9618 os limites */
static uint8_t up_to(unsigned v, unsigned most){ v &= 0xff; return (uint8_t)(v < most ? v : most); }
static void circle_move(uint8_t *w){
    if(!(w[0x22] & 0x80) || w[0x9614] >= 0x21) w[0x9614] = up_to(w[0x9614] + w[0x22], w[0x9617]);
    w[0x9615] = up_to(w[0x9615] + w[0x24], w[0x9618]);
}
void mg_c1_piece_circle_move_side(uint8_t *w, const uint8_t *rom){
    w[0x22] = (uint8_t)order(w, rom, 0);
    w[0x24] = (uint8_t)order(w, rom, 1);
    if(bits_side(w, *piece(w, FROM)) & 1) w[0x22] = (uint8_t)(0u - w[0x22]);
    circle_move(w);
    skip(w, 1);
}
void mg_c1_piece_circle_move(uint8_t *w, const uint8_t *rom){
    w[0x22] = (uint8_t)order(w, rom, 0);
    w[0x24] = (uint8_t)order(w, rom, 1);
    w[0x26] = (uint8_t)order(w, rom, 2);
    skip(w, 2);
    circle_move(w);
    w[0x9613] = up_to(w[0x9613] + w[0x26], w[0x9616]);
}
void mg_c1_piece_circle_end(uint8_t *w, const uint8_t *rom){ (void)rom; w[0x9614] = *piece(w, END_X); w[0x9615] = *piece(w, END_Y); again(w); }
void mg_c1_piece_circle_start(uint8_t *w, const uint8_t *rom){ (void)rom; w[0x9614] = *piece(w, START_X); w[0x9615] = *piece(w, START_Y); again(w); }
void mg_c1_piece_circle_ally(uint8_t *w, const uint8_t *rom){
    unsigned y = mg_c1_piece_ally(w);
    (void)rom;
    wr16(w + 0x22, rd16(w + 0x61b7 + y) + rd16(w + 0x61c5 + y) + rd16(w + 0x61d4 + y) + 8);
    wr16(w + 0x24, rd16(w + 0x61b9 + y) + rd16(w + 0x61c7 + y));
    again(w);
    w[0x9614] = w[0x22];
    w[0x9615] = w[0x24];
}
void mg_c1_piece_circle(uint8_t *w, const uint8_t *rom){ mg_c1_cut_circle(w, rom); again(w); }
void mg_c1_piece_circle_set(uint8_t *w, const uint8_t *rom){
    static const uint8_t TO[7] = {0x14, 0x15, 0x13, 0x17, 0x18, 0x16, 0x19};
    unsigned i;
    for(i = 0; i < 7; i++) w[0x9600 + TO[i]] = (uint8_t)order(w, rom, i);
    w[0x961a] = bits_side(w, *piece(w, FROM)) & 1 ? 0xc0 : 0x40;
    skip(w, 6);
}
/* recorte em triangulo: $6154/$6155 centro, $6156 tamanho, $6157 giro */
void mg_c1_piece_triangle_set(uint8_t *w, const uint8_t *rom){ unsigned i; for(i = 0; i < 4; i++) w[0x6154 + i] = (uint8_t)order(w, rom, i); skip(w, 3); }
void mg_c1_piece_triangle_move(uint8_t *w, const uint8_t *rom){
    w[0x22] = (uint8_t)order(w, rom, 0);
    w[0x24] = (uint8_t)order(w, rom, 1);
    if(*piece(w, FLIP) & 1) w[0x22] = (uint8_t)(0u - w[0x22]);
    w[0x6154] += w[0x22];
    w[0x6155] += w[0x24];
    w[0x6156] += order(w, rom, 2);
    w[0x6157] += order(w, rom, 3);
    skip(w, 3);
}
void mg_c1_piece_triangle_end(uint8_t *w, const uint8_t *rom){ (void)rom; w[0x6154] = *piece(w, END_X); w[0x6155] = *piece(w, END_Y); again(w); }
void mg_c1_piece_triangle_start(uint8_t *w, const uint8_t *rom){ (void)rom; w[0x6154] = *piece(w, START_X); w[0x6155] = *piece(w, START_Y); again(w); }
static void triangle(uint8_t *w, const uint8_t *rom, unsigned turn, const uint8_t *corners){
    unsigned i;
    w[0x24] = w[0x6156];
    for(i = 0; i < 6; i++) w[0x615b + i] = (uint8_t)(mg_c1_turn_sine(w, rom, (uint8_t)(turn + corners[i])) + 0x80);
    mg_c1_cut_triangle(w);
    again(w);
}
void mg_c1_piece_triangle(uint8_t *w, const uint8_t *rom){
    static const uint8_t CORNERS[6] = {0, 0x40, 0x55, 0x95, 0xaa, 0xea};
    triangle(w, rom, w[0x6157], CORNERS);
}
void mg_c1_piece_triangle_down(uint8_t *w, const uint8_t *rom){
    static const uint8_t CORNERS[6] = {0, 0x40, 0x50, 0x90, 0x90, 0x4a};
    w[0x10] = w[0x6157] ^ 0xff;
    triangle(w, rom, w[0x10], CORNERS);
}

/* ---- comandos: cores ---- */
/* Quanto clarear ou escurecer, guardado por parte da tela em $88BF-$88D0. */
void mg_c1_tone_add(uint8_t *w, const uint8_t *rom, unsigned tone){
    unsigned v = order(w, rom, 0), i;
    wr16(w + 0x1a, tone);
    for(i = 0; i < 3 && !(v & 0x80 >> i); i++);
    i = w[tone + i] & 0x1f;
    if(v & 0x10){ w[0x22] = v & 0xf; i -= w[0x22]; if(i & 0xe0) i = 0; }
    else{ i += v & 0xf; if(i & 0xe0) i = 0x1f; }
    w[0x10] = (uint8_t)i;
    w[0x12] = v & 0xe0;
    for(i = 0; i < 3; i++){ if(v & 0x80 >> i) w[tone + i] = w[0x10]; w[0x14 + 2 * i] = w[tone + i]; }
}
void mg_c1_tone_set(uint8_t *w, const uint8_t *rom, unsigned tone){
    unsigned v = order(w, rom, 0), i;
    wr16(w + 0x1a, tone);
    w[0x10] = v & 0x1f;
    for(i = 0; i < 3; i++) w[0x14 + 2 * i] = w[tone + i] = v & 0x80 >> i ? w[0x10] : 0;
}
enum { LETTERS, GROUND, BLOW, FOES, SPRITES, ALLIES };
static void tone_colors(uint8_t *w, unsigned from, unsigned count, int light){
    wr16(w + 0x10, from);
    w[0x12] = (uint8_t)count;
    if(light) mg_c1_colors_light(w); else mg_c1_colors_dark(w);
}
static void tone(uint8_t *w, const uint8_t *rom, unsigned part, int add, int light){
    static const unsigned FROM_[5] = {0x20, 0xa0, 0x60, 0x160, 0x100}, COUNT[5] = {4, 0x30, 0x10, 0x10, 0x30}, TONE[6] = {0x88bf, 0x88c2, 0x88c5, 0x88c8, 0x88cb, 0x88ce};
    unsigned i;
    if(add) mg_c1_tone_add(w, rom, TONE[part]); else mg_c1_tone_set(w, rom, TONE[part]);
    if(part == ALLIES) for(i = 0; i < 4; i++) tone_colors(w, 0x180 + 0x20 * i, light ? 0x10 : 0xc, light);
    else tone_colors(w, FROM_[part], COUNT[part], light);
    if(part == BLOW) tone_colors(w, 0x80, 8, light);
}
void mg_c1_piece_letters_lighter(uint8_t *w, const uint8_t *rom){ tone(w, rom, LETTERS, 1, 1); }
void mg_c1_piece_letters_darker(uint8_t *w, const uint8_t *rom){ tone(w, rom, LETTERS, 1, 0); }
void mg_c1_piece_letters_light(uint8_t *w, const uint8_t *rom){ tone(w, rom, LETTERS, 0, 1); }
void mg_c1_piece_letters_dark(uint8_t *w, const uint8_t *rom){ tone(w, rom, LETTERS, 0, 0); }
void mg_c1_piece_ground_lighter(uint8_t *w, const uint8_t *rom){ tone(w, rom, GROUND, 1, 1); }
void mg_c1_piece_ground_darker(uint8_t *w, const uint8_t *rom){ tone(w, rom, GROUND, 1, 0); }
void mg_c1_piece_ground_light(uint8_t *w, const uint8_t *rom){ tone(w, rom, GROUND, 0, 1); }
void mg_c1_piece_ground_dark(uint8_t *w, const uint8_t *rom){ tone(w, rom, GROUND, 0, 0); }
void mg_c1_piece_blow_lighter(uint8_t *w, const uint8_t *rom){ tone(w, rom, BLOW, 1, 1); }
void mg_c1_piece_blow_darker(uint8_t *w, const uint8_t *rom){ tone(w, rom, BLOW, 1, 0); }
void mg_c1_piece_blow_light(uint8_t *w, const uint8_t *rom){ tone(w, rom, BLOW, 0, 1); }
void mg_c1_piece_blow_dark(uint8_t *w, const uint8_t *rom){ tone(w, rom, BLOW, 0, 0); }
void mg_c1_piece_foes_lighter(uint8_t *w, const uint8_t *rom){ tone(w, rom, FOES, 1, 1); }
void mg_c1_piece_foes_darker(uint8_t *w, const uint8_t *rom){ tone(w, rom, FOES, 1, 0); }
void mg_c1_piece_foes_light(uint8_t *w, const uint8_t *rom){ tone(w, rom, FOES, 0, 1); }
void mg_c1_piece_foes_dark(uint8_t *w, const uint8_t *rom){ tone(w, rom, FOES, 0, 0); }
void mg_c1_piece_sprites_lighter(uint8_t *w, const uint8_t *rom){ tone(w, rom, SPRITES, 1, 1); }
void mg_c1_piece_sprites_darker(uint8_t *w, const uint8_t *rom){ tone(w, rom, SPRITES, 1, 0); }
void mg_c1_piece_sprites_light(uint8_t *w, const uint8_t *rom){ tone(w, rom, SPRITES, 0, 1); }
void mg_c1_piece_sprites_dark(uint8_t *w, const uint8_t *rom){ tone(w, rom, SPRITES, 0, 0); }
void mg_c1_piece_allies_lighter(uint8_t *w, const uint8_t *rom){ tone(w, rom, ALLIES, 1, 1); }
void mg_c1_piece_allies_darker(uint8_t *w, const uint8_t *rom){ tone(w, rom, ALLIES, 1, 0); }
void mg_c1_piece_allies_light(uint8_t *w, const uint8_t *rom){ tone(w, rom, ALLIES, 0, 1); }
void mg_c1_piece_allies_dark(uint8_t *w, const uint8_t *rom){ tone(w, rom, ALLIES, 0, 0); }
/* As $24 cores da fileira $28, a partir da $22, rodam uma casa. */
static unsigned colors_row(uint8_t *w){ wr16(w + 0x28, (rd16(w + 0x28) & 0xf0) << 1); return rd16(w + 0x28); }
void mg_c1_colors_turn_down(uint8_t *w){
    unsigned x, a, b;
    wr16(w + 0x22, w[0x22] << 1 & 0xff);
    w[0x25] = 0;
    x = colors_row(w) + w[0x22];
    a = rd16(w + 0x7e00 + x);
    b = rd16(w + 0x7c00 + x);
    wr16(w + 0x24, w[0x24] - 1u);
    do{ memmove(w + 0x7e00 + x, w + 0x7e02 + x, 2); memmove(w + 0x7c00 + x, w + 0x7c02 + x, 2); x += 2; add16(w + 0x24, 0xffff); }while(rd16(w + 0x24));
    wr16(w + 0x7c00 + x, b);
    wr16(w + 0x7e00 + x, a);
}
void mg_c1_colors_turn_up(uint8_t *w){
    unsigned x, a, b;
    wr16(w + 0x22, w[0x22] << 1 & 0xff);
    wr16(w + 0x24, (w[0x24] - 1u) & 0xff);
    x = colors_row(w) + ((2 * w[0x24] + w[0x22]) & 0xff);
    a = rd16(w + 0x7e00 + x);
    b = rd16(w + 0x7c00 + x);
    do{ memmove(w + 0x7e00 + x, w + 0x7dfe + x, 2); memmove(w + 0x7c00 + x, w + 0x7bfe + x, 2); x -= 2; add16(w + 0x24, 0xffff); }while(rd16(w + 0x24));
    wr16(w + 0x7c00 + x, b);
    wr16(w + 0x7e00 + x, a);
}
static void colors_turn(uint8_t *w, const uint8_t *rom, void (*turn)(uint8_t *)){
    unsigned a = order(w, rom, 0), b = order(w, rom, 1), clock = 0x6085 + (b >> 4);
    if(!w[clock]){
        w[0x22] = (uint8_t)(a >> 4);
        w[0x24] = a & 0xf;
        w[0x28] = (uint8_t)b;
        turn(w);
        w[clock] = b & 0xf;
    }
    w[clock]--;
    skip(w, 1);
}
void mg_c1_piece_colors_up(uint8_t *w, const uint8_t *rom){ colors_turn(w, rom, mg_c1_colors_turn_up); }
void mg_c1_piece_colors_down(uint8_t *w, const uint8_t *rom){ colors_turn(w, rom, mg_c1_colors_turn_down); }
