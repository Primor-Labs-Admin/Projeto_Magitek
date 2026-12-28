/* Mapa-mundi (banco EE), primeira parte: a camera deitada (Modo 7), o chao que entra
 * pelas bordas e o horizonte inclinado. */
#include "magitek_ee.h"
#include "magitek_hw.h"
#include "magitek_ee_piece.h"

#define TILTS 0xb862                                                           /* quanto o horizonte desce em cada uma das 32 colunas */

/* ---- tabelas ---- */
/* Para cada inclinacao de 1 a 31, em que degrau esta cada coluna do horizonte. */
void mg_ee_tilts_build(uint8_t *w){
    unsigned x = 0, y;
    for(wr16(w + 0x66, 1); rd16(w + 0x66) != 0x20; add16(w + 0x66, 1)){
        wr16(w + 0x58, 0xffe0);
        wr16(w + 0x5a, 0);
        for(y = 0; y < 32; y++){
            unsigned a = rd16(w + 0x66) * 2 + rd16(w + 0x58);
            if(!below(a, 0x20)){ add16(w + 0x5a, 1); a -= 0x40; }
            wr16(w + 0x58, a);
            wr16(w + TILTS + x++, rd16(w + 0x5a));
        }
    }
}
/* A metade de cima do ceu usa um azul e a de baixo outro. */
void mg_ee_sky_colors(void){
    unsigned i;
    mg_hw_out(0x2115, 0x80);
    mg_hw_out16(0x2116, 0x4c00);
    for(i = 0; i < 0x20; i++) mg_hw_out(0x2119, 0);
    for(i = 0; i < 0x20; i++) mg_hw_out(0x2119, 0x40);
}
void mg_ee_sky_clear(void){
    unsigned i;
    mg_hw_out16(0x2116, 0x4000);
    for(i = 0; i < 0x400; i++) mg_hw_out16(0x2118, 0);
    mg_hw_out16(0x2116, 0x5000);
    for(i = 0; i < 0x20; i++) mg_hw_out16(0x2118, 0);
}
/* Listas que mudam a perspectiva, a cor e a janela a cada linha da tela. Ao pe nao ha horizonte. */
static void lines_setup(uint8_t *w, int horizon){
    static const uint16_t LISTS[] = {0x9f, 0xa6, 0xad, 0xb4};
    unsigned i;
    for(i = 0; i < 4; i++) w[LISTS[i]] = 0xfc;
    w[0x6000] = w[0x6207] = 0xfc;
    for(i = 0; i < 4; i++) w[LISTS[i] + 3] = 0xe4;
    w[0x6003] = w[0x620a] = 0xe4;
    for(i = 0; i < 4; i++) w[LISTS[i] + 6] = 0;
    w[0x6006] = w[0x620d] = 0;
    for(i = 0; i < 4; i++) mg_hw_out16((uint16_t)(0x4342 + 0x10 * i), LISTS[i]);
    if(horizon) mg_hw_out16(0x4312, 0xbb);
    mg_hw_out16(0x4322, 0x6000);
    mg_hw_out16(0x4332, 0x6207);
    wr16(w + 0x6001, 0x6007);
    wr16(w + 0x6004, 0x60ff);
    wr16(w + 0x6208, 0x620e);
    wr16(w + 0x620b, 0x63fe);
    for(i = 0; i < 4; i++) mg_hw_out((uint16_t)(0x4340 + 0x10 * i), 0x42);
    for(i = 0; i < 4; i++) mg_hw_out((uint16_t)(0x4341 + 0x10 * i), (uint8_t)(0x1b + i));
    for(i = 0; i < 4; i++) mg_hw_out((uint16_t)(0x4344 + 0x10 * i), 0);
    for(i = 0; i < 4; i++) mg_hw_out((uint16_t)(0x4347 + 0x10 * i), 0);
    if(horizon){
        mg_hw_out(0x4310, 0x42);
        mg_hw_out(0x4311, 0x0f);
        mg_hw_out(0x4314, 0);
        mg_hw_out(0x4317, 0x7e);
    }
    mg_hw_out(0x4320, 0x42);
    mg_hw_out(0x4321, 0x32);
    mg_hw_out(0x4324, 0x7e);
    mg_hw_out(0x4327, 0x7e);
    mg_hw_out(0x4330, 0x44);
    mg_hw_out(0x4331, 0x26);
    mg_hw_out(0x4334, 0x7e);
    mg_hw_out(0x4337, 0x7e);
}
void mg_ee_lines_flying(uint8_t *w){ lines_setup(w, 1); }
void mg_ee_lines_walking(uint8_t *w){ lines_setup(w, 0); }
/* Do claro ao escuro nas linhas perto do horizonte, usado na descida da nave. */
void mg_ee_lines_glow(uint8_t *w){
    unsigned x = 0;
    wr16(w + 0x58, 0x1200);
    wr16(w + 0x5a, 0x900);
    do {
        w[0x6007 + x] = w[0x59] | 0x80;
        w[0x6008 + x] = w[0x5b] | 0x60;
        x += 2;
        add16(w + 0x58, 0u - 0x20);
        add16(w + 0x5a, 0u - 0x10);
    } while(rd16(w + 0x5a));
    for(; x != 0x200; x += 2) wr16(w + 0x6007 + x, 0);
}
/* O mosaico que se desfaz, oito degraus por quadro. */
void mg_ee_mosaic_step(uint8_t *w){
    if(w[0xff]) w[0xff] = (uint8_t)(w[0xff] - 8);
    mg_hw_out(0x2106, (w[0xff] & 0xf0) | 1);
}

/* ---- andar para a frente ---- */
/* Seno e cosseno do rumo dado, de 0 a 359 graus: os sinais ficam por conta de quem chama. */
static void heading_waves(uint8_t *w, const uint8_t *rom, unsigned angle){
    if(angle >= 180) angle -= 180;
    angle &= 0xff;
    wr16(w + 0x9b, rd16(rom + SINE + angle));
    wr16(w + 0x9d, rd16(rom + COSINE + angle));
}
static unsigned speed_part(uint8_t *w, unsigned wave){
    unsigned a = wave * w[SPEED];
    wr16(w + 0x6a, a);
    a = wave * w[SPEED + 1] + w[0x6b];
    wr16(w + 0x6a, a);
    return rd16(w + 0x6a);
}
static void move_along(uint8_t *w, unsigned at, unsigned passed, unsigned by, int back){
    uint32_t v = rd16(w + at) | (uint32_t)rd16(w + at + 2) << 16;
    v = back ? v - by : v + by;
    wr16(w + at, (unsigned)(v & 0xffff));
    wr16(w + at + 2, (unsigned)(v >> 16));
    add16(w + passed, back ? 0u - by : by);
}
void mg_ee_move(uint8_t *w, const uint8_t *rom){
    unsigned angle = rd16(w + (rd16(w + 0x1e) & 0x20 ? 0x75 : HEADING));
    heading_waves(w, rom, angle);
    w[0x5b] = angle < 180;
    w[0x5a] = angle >= 270 || angle < 90;
    wr16(w + 0x6b, 0);
    move_along(w, 0x37, PASSED_Y, speed_part(w, w[0x9d]), w[0x5a]);
    move_along(w, 0x33, PASSED_X, speed_part(w, w[0x9b]), w[0x5b]);
    wr16(w + AT_X, rd16(w + AT_X) & 0xfff);
    wr16(w + AT_Y, rd16(w + AT_Y) & 0xfff);
}

/* ---- o chao que entra pelas bordas ---- */
/* Cada casa do mapa vale quatro ladrilhos; a tela guarda 64 x 64 casas em volta da camera. O mapa grande tem
 * 256 x 256 casas e o do canal submarino 128 x 128. */
static void ground_edges(uint8_t *w, unsigned bits){
    unsigned mask = (1u << (bits + 4)) - 1, across = (1u << bits) - 1, rows = across << bits, x, y, i, passed;
    const uint8_t *map = w + HIGH, *art = w + 0x6f50;
    w[0x60] = 0x7f;
    wr16(w + 0x5a, (rd16(w + AT_X) - 0x200) & mask);
    wr16(w + 0x5c, (rd16(w + AT_Y) - 0x200) & mask);
    x = rd16(w + 0x5a) >> 3 & 0x7e;
    passed = rd16(w + PASSED_Y);
    if(!below(passed, 0x1000) || minus(passed)){                               /* andou uma casa para baixo ou para cima: uma linha nova */
        unsigned row = rd16(w + 0x5c) << (bits - 4), edge = rd16(w + 0x5c) << 4;
        if(!below(passed, 0x1000)){ passed -= 0x1000; row += 0x3fu << bits; edge -= 0x100; } else passed += 0x1000;
        wr16(w + PASSED_Y, passed);
        wr16(w + 0x5e, row & rows);
        wr16(w + ROW_AT, edge & 0x3f00);
        y = rd16(w + 0x5a) >> 4 & across;
        for(i = 0; i < 0x40; i++){
            const uint8_t *tile = art + 4 * map[(rd16(w + 0x5e) + y) & 0xffff];
            memcpy(w + 0x6d50 + x, tile, 2);
            memcpy(w + 0x6dd0 + x, tile + 2, 2);
            y = (y + 1) & across;
            x = (x + 2) & 0x7f;
        }
        wr16(w + 0x66, 0);
        wr16(w + COLUMN_AT, 0x8000);
        return;
    }
    wr16(w + ROW_AT, 0x8000);
    x = rd16(w + 0x5c) >> 3 & 0x7e;
    passed = rd16(w + PASSED_X);
    if(below(passed, 0x1000) && !minus(passed)){ wr16(w + COLUMN_AT, 0x8000); return; }
    {
        unsigned column = rd16(w + 0x5a) >> 4, edge = rd16(w + 0x5a) >> 3;
        if(!below(passed, 0x1000)){ passed -= 0x1000; column += 0x3f; edge -= 2; } else passed += 0x1000;
        wr16(w + PASSED_X, passed);
        wr16(w + 0x5e, column & across);
        wr16(w + COLUMN_AT, edge & 0x7e);
        y = rd16(w + 0x5c) << (bits - 4) & rows;
        for(i = 0; i < 0x40; i++){
            const uint8_t *tile = art + 4 * map[(rd16(w + 0x5e) + y) & 0xffff];
            w[0x6e50 + x] = tile[0];
            w[0x6ed0 + x] = tile[1];
            w[0x6e51 + x] = tile[2];
            w[0x6ed1 + x] = tile[3];
            y = (y + (1u << bits)) & rows;
            x = (x + 2) & 0x7f;
        }
        wr16(w + 0x66, 0);
    }
}
void mg_ee_ground_edges(uint8_t *w){ ground_edges(w, 8); }
void mg_ee_ground_edges_small(uint8_t *w){ ground_edges(w, 7); }
/* O chao inteiro em volta da camera, ao chegar. */
static void ground_all(uint8_t *w, unsigned bits){
    unsigned mask = (1u << (bits + 4)) - 1, across = (1u << bits) - 1, rows = across << bits, x, y, i, j;
    const uint8_t *map = w + HIGH, *art = w + 0x6f50;
    w[0x60] = 0x7f;
    wr16(w + 0x5c, rd16(w + AT_Y) - 0x200);
    if(bits == 7) wr16(w + 0x5c, rd16(w + 0x5c) & mask);
    wr16(w + 0x5e, rd16(w + 0x5c) << (bits - 4) & rows);
    wr16(w + 0x6a, rd16(w + 0x5c) << 4 & 0x3f00);
    wr16(w + 0x5a, (rd16(w + AT_X) - 0x200) & mask);
    x = (rd16(w + 0x5a) >> 3 & 0x7e) | rd16(w + 0x6a);
    y = rd16(w + 0x5a) >> 4 & across;
    for(i = 0; i < 0x40; i++){
        for(j = 0; j < 0x40; j++){
            const uint8_t *tile = art + 4 * map[(rd16(w + 0x5e) + y) & 0xffff];
            memcpy(w + 0x2000 + x, tile, 2);
            memcpy(w + 0x2080 + x, tile + 2, 2);
            y = (y + 1) & across;
            x = (x + 2) & 0x3f7f;
        }
        y = (y - 0x40) & across;
        x = (x + 0x100) & 0x3f7f;
        add16(w + 0x5e, 1u << bits);
        if(bits == 7) wr16(w + 0x5e, rd16(w + 0x5e) & rows);
    }
    wr16(w + 0x66, 0);
    wr16(w + 0x68, 0);
    mg_hw_out16(0x2115, 0);
    mg_hw_out16(0x2116, 0);
    mg_hw_out16(0x4300, 0x1800);
    mg_hw_out16(0x4302, 0x2000);
    mg_hw_out16(0x4304, 0x7e);
    mg_hw_out16(0x4305, 0x4000);
    mg_hw_out16(0x420a, 0x100);
}
void mg_ee_ground_all(uint8_t *w){ ground_all(w, 8); }
void mg_ee_ground_all_small(uint8_t *w){ ground_all(w, 7); }

/* ---- o horizonte ---- */
static unsigned tilt_row(unsigned tilt){ return ((tilt & 0xff) << 8 | tilt >> 8) >> 3; }
/* A linha em que o ceu acaba, coluna a coluna, para o deslocamento vertical do fundo. */
void mg_ee_horizon_lines(uint8_t *w){
    unsigned tilt = rd16(w + TILT), y = 0, i, high = 0xe0 - rd16(w + TOP);
    if(!tilt){
        for(i = high & 0xffff; i; i--, y += 2) wr16(w + 0x690e + y, rd16(w + SPIN));
    } else {
        unsigned x = tilt_row(minus(tilt) ? 0x10000 - tilt : tilt);
        for(wr16(w + 0x66, ((high + 8) & 0xffff) >> 3); rd16(w + 0x66); add16(w + 0x66, 0xffff)){
            unsigned drop = w[TILTS + x++], line;
            if(!minus(tilt)) wr16(w + 0x58, drop);
            line = minus(tilt) ? rd16(w + SPIN) + drop : rd16(w + SPIN) - drop;
            for(i = 0; i < 8; i++, y += 2) wr16(w + 0x690e + y, line);
        }
    }
    wr16(w + 0xbb, high | 0x80);
    wr16(w + 0xbc, 0x690e);
}
/* As cinco fileiras de quinze pecas de nevoa que escondem a emenda entre o ceu e o chao. */
static void haze_column(uint8_t *w, unsigned y){
    unsigned i, a = w[0x58], carry = 0;
    for(i = 0; i < 5; i++){
        if(i){ a = (a & 0xff) + 0x10 + carry; carry = a >> 8; }
        w[0x6c01 + 0x3c * i + y] = (uint8_t)a;
    }
}
static void haze_art(uint8_t *w, unsigned y, unsigned kind){
    static const uint8_t FIRST[] = {0x00, 0x04, 0x08, 0x0c, 0x20};
    unsigned i;
    for(i = 0; i < 5; i++) w[0x6c02 + 0x3c * i + y] = (uint8_t)(FIRST[i] + kind);
}
static int haze_step(uint8_t *w, unsigned x, unsigned by){
    if(w[TILTS + x] == w[0x5a]) return 0;
    w[0x5a] = w[TILTS + x];
    w[0x58] = (uint8_t)(w[0x58] + by);
    return 1;
}
void mg_ee_haze(uint8_t *w){
    unsigned tilt = rd16(w + TILT), y = 0, x, i;
    if(!tilt){
        wr16(w + 0x58, 0xc0 - rd16(w + TOP));
        for(w[0x5a] = 0; y != 0x12c; w[0x5a] = (w[0x5a] + 0x14) & 0x2f, w[0x58] = (uint8_t)(w[0x58] + 0x10))
            for(i = 0; i < 15; i++, y += 4){ w[0x6c01 + y] = w[0x58]; w[0x6c02 + y] = w[0x5a]; }
        return;
    }
    x = tilt_row(minus(tilt) ? 0x10000 - tilt : tilt);
    wr16(w + 0x58, 0xc0 - rd16(w + TOP) + (minus(tilt) ? 0 : tilt));
    w[0x5a] = w[TILTS + x++];
    for(w[0x66] = 15; ; y += 4, x++){
        if(minus(tilt)){
            haze_art(w, y, haze_step(w, x++, 1) ? 2 : 0);
            haze_column(w, y);
            haze_step(w, x, 1);
        } else {
            haze_column(w, y);
            haze_art(w, y, haze_step(w, x++, 0xff) ? 1 : 0);
            haze_step(w, x, 0xff);
        }
        if(!--w[0x66]) break;
    }
}
/* A borda do ceu, 32 colunas, direto na memoria de video. */
void mg_ee_sky_edge(uint8_t *w){
    unsigned tilt = rd16(w + TILT), x, i, a = w[TOP] - 0x64u;
    mg_hw_out16(0x2115, 0);
    mg_hw_out16(0x2116, 0x4c20);
    if(!tilt){
        mg_hw_out_twice(0x2110, a & 0xff);
        for(i = 0; i < 0x20; i++) mg_hw_out(0x2118, (uint8_t)a);
        return;
    }
    x = tilt_row(minus(tilt) ? 0x10000 - tilt : tilt);
    if(!minus(tilt)){ wr16(w + 0x5a, tilt); a -= w[0x5a]; }
    w[0x58] = (uint8_t)a;
    mg_hw_out_twice(0x2110, w[0x58]);
    for(i = 0; i < 0x20; i++, x++) mg_hw_out(0x2118, (uint8_t)(minus(tilt) ? a - w[TILTS + x] : a + w[TILTS + x]));
}

/* ---- a perspectiva ---- */
/* Quantas linhas o chao ocupa, onde comecam as quatro listas e quanto a distancia cresce de uma linha para a outra. */
static void ground_lines(uint8_t *w, const uint8_t *rom, unsigned last){
    unsigned n = rd16(w + TOP), far, near, by;
    int nearer;
    if(n >= 0xe1){ wr16(w + 0x89, 0x1c0 - n); n = 0xe0; } else wr16(w + 0x89, n);
    wr16(w + 0xa0, 2 * n + 0x140); wr16(w + 0xa3, 2 * n + 0x238);
    wr16(w + 0xa7, 2 * n + 0x300); wr16(w + 0xaa, 2 * n + 0x3f8);
    wr16(w + 0xae, 2 * n + 0x4c0); wr16(w + 0xb1, 2 * n + 0x5b8);
    wr16(w + 0xb5, 2 * n + last); wr16(w + 0xb8, 2 * n + last + 0xf8);
    far = rd16(w + 0x8f); near = rd16(w + 0x8d); nearer = far < near;
    by = divided(nearer ? near - far : far - near, w[0x89]);
    heading_waves(w, rom, rd16(w + HEADING));
    wr16(w + 0x95, nearer ? 0u - by : by);
    if(rd16(w + 0x89) < 0x7e){ wr16(w + 0x66, rd16(w + 0x89)); wr16(w + 0x68, 0); }
    else { w[0x66] = 0x7e; wr16(w + 0x68, rd16(w + 0x89) - 0x7e); }
    memcpy(w + 0x97, w + 0x8b, 2);
    memcpy(w + 0x99, w + 0x8d, 2);
}
static unsigned line_scale(uint8_t *w){
    unsigned q = divided(rd16(w + 0x97), w[0x9a]);
    add16(w + 0x99, rd16(w + 0x95));
    return q;
}
static unsigned line_part(uint8_t *w, unsigned wave){
    wr16(w + 0x6a, w[0x6d] * wave);
    return rd16(w + 0x6b) + w[0x6e] * wave;
}
static void turned_line(uint8_t *w, unsigned y, unsigned at, int cosine_back, int sine_back){
    unsigned a;
    wr16(w + 0x6d, line_scale(w));
    a = line_part(w, w[0x9d]);
    wr16(w + 0x300 + at + y, cosine_back ? 0u - a : a);
    a = line_part(w, w[0x9b]);
    wr16(w + 0x4c0 + at + y, sine_back ? 0u - a : a);
    wr16(w + 0x680 + at + y, sine_back ? a : 0u - a);
}
/* A camera virada para qualquer lado. */
void mg_ee_view_turned(uint8_t *w, const uint8_t *rom){
    unsigned angle = rd16(w + HEADING), y;
    int cosine_back = angle >= 90 && angle < 270, sine_back = angle >= 180;
    wr16(w + 0x6b, 0);
    wr16(w + 0x6e, 0);
    w[0x67] = 0;
    ground_lines(w, rom, 0x140);
    y = 0;
    do { turned_line(w, y, 0, cosine_back, sine_back); y = (y + 2) & 0xff; add16(w + 0x66, 0xffff); } while(rd16(w + 0x66));
    for(y = 0; add16(w + 0x68, 0xffff), !minus(rd16(w + 0x68)); y = (y + 2) & 0xff) turned_line(w, y, 0xfc, cosine_back, sine_back);
}
/* A camera sempre para o norte. */
static void straight_line(uint8_t *w, unsigned y, unsigned at){
    unsigned q = line_scale(w);
    wr16(w + 0x4c0 + at + y, 0);
    wr16(w + 0x680 + at + y, 0);
    wr16(w + 0x300 + at + y, q);
    wr16(w + 0x840 + at + y, q);
}
void mg_ee_view_straight(uint8_t *w, const uint8_t *rom){
    unsigned x, y;
    ground_lines(w, rom, 0x680);
    x = w[0x66]; y = 0;
    do { mg_hw_out(0x4207, w[0x9b]); straight_line(w, y, 0); y = (y + 2) & 0xff; x = (x - 1) & 0xff; } while(x);
    for(x = w[0x68] - 1u, y = 0; !(x & 0x80); x--, y = (y + 2) & 0xff){ mg_hw_out(0x4207, w[0x9b]); straight_line(w, y, 0xfc); }
}
/* A arte do chao tem 4 bits por ponto; a tela quer 8, com a paleta de cada desenho nos 4 de cima. */
void mg_ee_ground_art(uint8_t *w){
    unsigned x, half, i, at = 0x7350;
    mg_hw_out16(0x2116, 0);
    mg_hw_out(0x2115, 0x80);
    for(x = 0; x < 0x80; x++)
        for(half = 0; half < 2; half++){
            w[0x58] = (uint8_t)(half ? w[0x9350 + x] & 0xf0 : w[0x9350 + x] << 4);
            for(i = 0; i < 0x20; i++, at++){
                mg_hw_out(0x2119, (w[at] & 15) | w[0x58]);
                mg_hw_out(0x2119, (w[at] >> 4) | w[0x58]);
            }
        }
    mg_hw_wram_seek(at);
}
