/* Mapa-mundi (banco EE), quarta parte: o que entra na memoria ao chegar, o que vai para a tela a
 * cada quadro e as trocas com o resto do jogo. */
#include "magitek_ee.h"
#include "magitek_c0.h"
#include "magitek_c3.h"
#include "magitek_hw.h"
#include "magitek_ee_piece.h"

/* ---- copias para o video ---- */
static void send_by(unsigned way, unsigned from, unsigned bank, unsigned size){
    mg_hw_out16(0x4300, way);
    mg_hw_out16(0x4302, from);
    mg_hw_out(0x4304, (uint8_t)bank);
    mg_hw_out16(0x4305, size);
    mg_hw_out(0x420b, 1);
}
static void send(unsigned to, unsigned way, unsigned from, unsigned bank, unsigned size){
    mg_hw_out(0x2115, 0x80);
    mg_hw_out16(0x2116, to);
    send_by(way, from, bank, size);
}
static void send_colors(void){ mg_hw_out(0x2121, 0); send_by(0x2200, 0xe000, 0x7e, 0x200); }
/* Cores do cartucho para o video, e de volta para a memoria. */
void mg_ee_colors_fetch(const uint8_t *w){
    mg_hw_out(0x2121, 0);
    send_by(0x2200, rd16(w + 0x6a), w[0x6c], 0x200);
    mg_hw_out(0x2121, 0);
    send_by(0x3b80, 0xe000, 0x7e, 0x200);
}
void mg_ee_send_sky(void){ send(0x5000, 0x1801, 0x2000, 0x7e, 0x2000); }
void mg_ee_send_sky_map(void){ send(0x4400, 0x1801, 0x2000, 0x7e, 0x1000); }
void mg_ee_send_pieces(void){ send(0x6000, 0x1801, 0x2000, 0x7e, 0x4000); }
/* 256 ladrilhos lisos, um de cada cor: os pontos do canal submarino. */
void mg_ee_send_plain(uint8_t *w){
    unsigned i;
    mg_hw_out(0x2115, 0x80);
    mg_hw_out16(0x2116, 0);
    for(i = 0; i < 0x100; i++){ wr16(w + 0x58, i); send_by(0x1908, 0x58, 0, 0x40); }
}
void mg_ee_send_trench_lines(const uint8_t *w){
    send(0, 0x1900, rd16(w + 0x6a), w[0x6c], 0x2b8);
    mg_hw_out16(0x2116, 0);
    send_by(0x3a80, 0x800, 0x7f, 0x2b8);
}
/* A agua que se mexe fica guardada na memoria, e cada linha dela anda num ritmo. */
void mg_ee_water_start(uint8_t *w){
    static const uint8_t PACES[] = {0x80, 0x00, 0x40, 0x10, 0xa0, 0x60, 0x30, 0xb0, 0xf0, 0x20, 0x70, 0xc0, 0xd0, 0x50, 0x90, 0xe0};
    mg_hw_out(0x2115, 0x80);
    mg_hw_out16(0x2116, 0x1100);
    send_by(0x3a80, 0xb750, 0x7e, 0x80);
    mg_hw_out16(0x2116, 0x1500);
    send_by(0x3a80, 0xb7d0, 0x7e, 0x80);
    memcpy(w + 0xb850, PACES, sizeof PACES);
}
void mg_ee_water(uint8_t *w){
    unsigned x;
    for(x = 0; x < 16; x++){
        uint8_t *line = w + 0xb750 + 8 * (x < 8 ? x : x + 8), first = line[0];
        unsigned pace = w[0xb850 + x] + 0x10;
        w[0xb850 + x] = (uint8_t)pace;
        if(pace <= 0xff) continue;
        memmove(line, line + 1, 7);
        line[7] = line[0x40];
        memmove(line + 0x40, line + 0x41, 7);
        line[0x47] = first;
    }
    if(rd16(w + WORLD) & 3) return;
    wr16(w + 0xb860, (rd16(w + 0xb860) - 1) & 15);
    if(!w[0xb860]){                                              /* as tres cores do mar do primeiro mundo */
        uint8_t last[2];
        memcpy(last, w + 0xe0de, 2);
        memmove(w + 0xe0de, w + 0xe0da, 2);
        memmove(w + 0xe0da, w + 0xe0dc, 2);
        memcpy(w + 0xe0dc, last, 2);
        wr16(w + 0xb860, 0x10);
    }
}

/* ---- a cada quadro ---- */
static void send_edge(unsigned to, unsigned from, unsigned size, unsigned step){
    mg_hw_out16(0x2116, to);
    mg_hw_out16(0x4300, 0x1800);
    mg_hw_out16(0x4302, from);
    mg_hw_out(0x4304, 0x7e);
    mg_hw_out16(0x4305, size);
    mg_hw_out(0x2115, (uint8_t)step);
    mg_hw_out(0x420b, 1);
}
static void send_edges(const uint8_t *w){
    unsigned row = rd16(w + ROW_AT), column = rd16(w + COLUMN_AT);
    if(!minus(row)) send_edge(row, 0x6d50, 0x100, 0);
    else if(!minus(column)){ send_edge(column, 0x6e50, 0x80, 2); send_edge(column + 1, 0x6ed0, 0x80, 2); }
}
static void send_place(uint8_t *w, unsigned x, unsigned y){
    wr16(w + 0x77, (x - rd16(w + 0x7b)) & 0x1fff);
    wr16(w + 0x79, (y - rd16(w + 0x7d)) & 0x1fff);
    mg_hw_out_twice(0x210d, rd16(w + 0x77));
    mg_hw_out_twice(0x210e, rd16(w + 0x79));
    mg_hw_out_twice(0x211f, x);
    mg_hw_out_twice(0x2120, y);
}
static void send_place_walking(uint8_t *w){
    wr16(w + 0xfa, (rd16(w + AT_X) + 8) & 0xfff);
    wr16(w + 0xfc, (rd16(w + AT_Y) - 2) & 0xfff);
    send_place(w, rd16(w + 0xfa), rd16(w + 0xfc));
}
static void send_piece_list(void){
    mg_hw_out(0x4300, 0);
    mg_hw_out(0x4301, 4);
    mg_hw_out16(0x4302, 0x6b30);
    mg_hw_out(0x4304, 0x7e);
    mg_hw_out16(0x4305, 0x220);
    mg_hw_out(0x420b, 1);
}
static void send_water(void){
    send(0x1100, 0x1900, 0xb750, 0x7e, 0x80);
    mg_hw_out16(0x2116, 0x1500);
    send_by(0x1900, 0xb7d0, 0x7e, 0x80);
}
static void send_light(const uint8_t *w){ mg_hw_out(0x2100, w[LIGHT] ? w[LIGHT] : 0x80); }
static void send_lists(uint8_t *w){
    w[0xfa] = (uint8_t)((w[FLAGS] & 1 ? 4 : 0) | (w[FLAGS] & 2 ? 8 : 0));
    mg_hw_out(0x420c, w[0xfa] | 0xf2);
}
void mg_ee_video_flying(uint8_t *w, const uint8_t *rom){
    w[FRAME_DONE]++;
    mg_c3_clock_tick(w);
    mg_c0_sprite_send_one(w, rom, w[0xf7], 0x6f00);
    send_edges(w);
    send_colors();
    send_place(w, rd16(w + AT_X), rd16(w + AT_Y));
    send_piece_list();
    if(w[WORLD] != 2) send_water();
    send_light(w);
    send_lists(w);
}
void mg_ee_video_walking(uint8_t *w, const uint8_t *rom){
    w[FRAME_DONE]++;
    mg_c3_clock_tick(w);
    if(w[STATE] & 0x20){ send_place_walking(w); mg_hw_out(0x420c, 0xf0); return; }
    if(w[STATE] & 0x80) return;
    mg_c0_sprite_send_one(w, rom, w[0xf7], 0x6f00);
    send_edges(w);
    send_colors();
    send_place_walking(w);
    send_piece_list();
    send_water();
    mg_hw_out(0x420c, 0xf0);
    send_light(w);
}
void mg_ee_video_opening(uint8_t *w){
    w[FRAME_DONE]++;
    send_colors();
    send_place(w, rd16(w + AT_X), rd16(w + AT_Y));
    send_piece_list();
    send_light(w);
    send_lists(w);
}
/* O canal submarino e desenhado ponto a ponto na memoria e enviado em duas metades. */
static void send_trench(unsigned from, unsigned to, unsigned end){
    mg_hw_out(0x2115, 0);
    for(; from != end; from += 0x100, to += 0x80){
        mg_hw_out16(0x2116, to);
        mg_hw_out(0x4300, 0);
        mg_hw_out(0x4301, 0x18);
        mg_hw_out16(0x4302, from);
        mg_hw_out(0x4304, 0x7f);
        mg_hw_out(0x4305, 0x50);
        mg_hw_out(0x4306, 0);
        mg_hw_out(0x420b, 1);
    }
}
void mg_ee_video_trench(uint8_t *w){
    w[0xfa]++;
    mg_c3_clock_tick(w);
    mg_hw_out_twice(0x211f, 0x200);
    mg_hw_out_twice(0x2120, 0x1e0);
    mg_hw_out_twice(0x211b, rd16(w + 0x3d));
    mg_hw_out_twice(0x211c, rd16(w + 0x3f));
    mg_hw_out_twice(0x211d, rd16(w + 0x41));
    mg_hw_out_twice(0x211e, rd16(w + 0x3d));
    if(w[FRAME_DONE]) send_trench(0xa618, 0x1318, 0xe418);
    else { send_colors(); mg_hw_out_twice(0x210d, 0x180); mg_hw_out_twice(0x210e, 0x170); }
    w[0xfe] = 0;
    mg_hw_out(0x4209, 0x10);
    mg_hw_out(0x4200, 0xb1);
}
/* ---- no meio do quadro ---- */
void mg_ee_line_flying(void){ mg_hw_out(0x2105, 7); }
void mg_ee_line_riding(uint8_t line){                                          /* o chocobo corta a tela em duas alturas */
    if(line >= 0x90) mg_hw_out(0x2131, 0x63);
    else { mg_hw_out(0x4209, 0x9c); mg_hw_out(0x2105, 7); }
}
void mg_ee_line_ending(void){ mg_hw_out(0x2105, 7); mg_hw_out(0x2130, 2); mg_hw_out(0x2131, 0xa3); }
void mg_ee_line_trench(uint8_t *w){
    if(!w[0xfe]){ w[0xfe]++; mg_hw_out(0x4209, 0xd0); mg_hw_out(0x2100, w[LIGHT]); return; }
    mg_hw_out(0x4200, 0x81);
    mg_hw_out(0x2100, 0x80);
    if(w[FRAME_DONE]) send_trench(0x9618, 0xb18, 0xa618);
}
/* As linhas marcadas do quadro que esta na tela, conforme o programa em $1504. */
static void marked_lines(uint8_t *w){
    if(!(mg_hw_interrupts() & 0x30)) return;
    mg_hw_wait_line();
    switch(rd16(w + 0x1505)){
    case 0xa6b7: mg_ee_line_flying(); break;
    case 0xa6cf: mg_ee_line_riding(0); mg_hw_wait_line(); mg_ee_line_riding(0xa0); break;
    case 0xa707: mg_ee_line_ending(); break;
    case 0xaa35: mg_ee_line_trench(w); mg_hw_wait_line(); mg_ee_line_trench(w); break;
    }
}
/* Uma volta da espera. As linhas vem primeiro: quem espera ja preparou a tela ($2105 do ceu, altura da linha) no comeco
 * deste quadro, e a parte de video, no fim dele, ja e a do seguinte. */
static void video(uint8_t *w, const uint8_t *rom){
    switch(rd16(w + 0x1501)){
    case 0xa509: mg_ee_video_flying(w, rom); break;
    case 0xa728: mg_ee_video_walking(w, rom); break;
    case 0xa94d: mg_ee_video_trench(w); break;
    case 0xab4d: mg_ee_video_opening(w); break;
    }
}
static void one_frame(uint8_t *w, const uint8_t *rom){ marked_lines(w); mg_hw_wait(); video(w, rom); }
/* A espera que ja mostrou um quadro: o que falta dela. */
void mg_ee_wait_resume(uint8_t *w, const uint8_t *rom){ video(w, rom); mg_ee_wait(w, rom); }
void mg_ee_wait(uint8_t *w, const uint8_t *rom){ mg_ee_wait_frames(w, rom, 1); }
void mg_ee_wait_frames(uint8_t *w, const uint8_t *rom, unsigned n){ while(w[FRAME_DONE] < n) one_frame(w, rom); w[FRAME_DONE] = 0; }
void mg_ee_wait_trench(uint8_t *w, const uint8_t *rom, unsigned n){ while(w[0xfa] < n) one_frame(w, rom); }
static void vectors(uint8_t *w, unsigned video, unsigned line){
    static const uint8_t JUMP = 0x5c, BANK = 0xee;
    w[0x1500] = JUMP;
    wr16(w + 0x1501, video);
    w[0x1503] = BANK;
    if(!line) return;
    w[0x1504] = JUMP;
    wr16(w + 0x1505, line);
    w[0x1507] = BANK;
}

/* ---- compactados ---- */
/* Como mg_c2_unpack, com o tamanho e a janela em outro lugar. */
void mg_ee_unpack(uint8_t *w, const uint8_t *rom){
    const uint8_t *from = rom + ((rd16(w + 0xd2) | (unsigned)w[0xd4] << 16) & 0x3fffff);
    unsigned y = 2, x = 0xffde;
    memcpy(w + 0xdb, from, 2);
    mg_hw_wram_seek(rd16(w + 0xd5) | (unsigned)(w[0xd7] & 1) << 16);
    w[0xdd] = 1;
    memset(w + 0xf800, 0, 0x800);
    do {
        unsigned literal;
        if(!--w[0xdd]){ w[0xdd] = 8; w[0xde] = from[y++]; }
        literal = w[0xde] & 1;
        w[0xde] >>= 1;
        if(literal){
            uint8_t c = from[y];
            mg_hw_wram_put(w, c);
            w[x] = c;
            x = x == 0xffff ? 0xf800 : x + 1;
        } else {
            unsigned at = from[y] | (from[y + 1] | 0xf8u) << 8;
            y++;
            wr16(w + 0xd8, y);
            for(w[0xda] = (uint8_t)((from[y] >> 3) + 3); w[0xda]; w[0xda]--){
                uint8_t c = w[at];
                mg_hw_wram_put(w, c);
                w[x] = c;
                x = x == 0xffff ? 0xf800 : x + 1;
                at = at == 0xffff ? 0xf800 : at + 1;
            }
        }
        y++;
    } while(y != rd16(w + 0xdb));
}
static void pointer(uint8_t *w, const uint8_t *rom, unsigned from){ memcpy(w + 0xd2, rom + EE(from), 3); }
static void unpack_now(uint8_t *w, const uint8_t *rom, unsigned to, unsigned bank){
    wr16(w + 0xd5, to);
    w[0xd7] = (uint8_t)bank;
    mg_ee_unpack(w, rom);
}
void mg_ee_unpack_to(uint8_t *w, const uint8_t *rom, unsigned from, unsigned to){ pointer(w, rom, from); unpack_now(w, rom, to, 0x7e); }
void mg_ee_unpack_at(uint8_t *w, const uint8_t *rom, unsigned from, unsigned to){ wr16(w + 0xd2, from); w[0xd4] = 0xd8; unpack_now(w, rom, to, 0x7e); }

/* ---- o canal submarino ---- */
/* Doze larguras de cada ponto, do fundo para a frente: a arte de 4 bits vira de 8, e depois um espelho dela. */
void mg_ee_trench_art(uint8_t *w, const uint8_t *rom){
    const uint8_t *from = w + 0xa000;
    unsigned x, i, row, at, y;
    mg_hw_wram_seek(0x2000);
    for(row = w[0x66] = 0x1d; row; row = --w[0x66]) for(x = 0x18; x; x -= 2){
        unsigned size = rd16(rom + EE(0x99d1) + x);
        wr16(w + 0x68, x);
        wr16(w + 0x5a, size & 1);
        w[0x58] = *from++;
        for(i = 0; i < size >> 1; i++, from++){
            mg_hw_wram_put(w, *from & 0xf0 ? (*from >> 4) | w[0x58] : 0);
            mg_hw_wram_put(w, *from & 15 ? (*from & 15) | w[0x58] : 0);
        }
        if(size & 1){ mg_hw_wram_put(w, *from & 0xf0 ? (*from >> 4) | w[0x58] : 0); from++; }
    }
    mg_hw_wram_seek(0x68d9);
    y = 0;
    wr16(w + 0x66, 12);
    for(; w[0x66]; w[0x66]--) for(x = 0x18; x; x -= 2){
        unsigned size = rd16(rom + EE(0x99eb) + x);
        for(i = size & 0xff; i; i--){ y += size; for(at = 0; at < size; at++) mg_hw_wram_put(w, w[(0x1fff + y - at) & 0xffff]); }
        w[0x58] = 0;
    }
    wr16(w + 0x68, 0);
    wr16(w + 0x5a, 0);
}
/* Os pontos do fundo para a frente, cada vez maiores: 4 de lado la longe, 16 aqui perto. */
void mg_ee_trench_draw(uint8_t *w){
    static const struct { uint16_t end; uint8_t size; } BANDS[] = {
        {0x300, 4}, {0x3c0, 5}, {0x420, 6}, {0x480, 7}, {0x4e0, 8}, {0x510, 9}, {0x540, 10}, {0x570, 11}, {0x5a0, 12}, {0x5d0, 14}, {0x600, 16}
    };
    uint8_t *map = w + HIGH;
    unsigned y = 0x1e0, band, i, j;
    w[FRAME_DONE] = 0;
    w[0xfa] = 0;
    for(i = 0; i < 0x50; i++) memset(map + 0x9618 + 0x100 * i, 0, 0x50);
    for(band = 0; band < sizeof BANDS / sizeof *BANDS; band++){
        unsigned size = BANDS[band].size, left = (size - 1) / 2;
        for(; y != BANDS[band].end; y += 4){
            unsigned from = rd16(map + 0x814 - 2 * band + rd16(map + y + 2)), x = rd16(map + y);
            mg_hw_wram_seek(from | (mg_hw_wram_tell() & 0));
            if(!x) continue;
            wr16(map + 0xc5c, y);
            for(i = 0; i < size; i++, x = (x - 0x100) & 0xffff) for(j = 0; j < size; j++, from++) if(w[from & 0xffff]) map[(0x8000 - left + j + x) & 0xffff] = w[from & 0xffff];
            mg_hw_wram_seek(from);
        }
    }
    wr16(w + FRAME_DONE, 1);
}

/* ---- guardar e devolver a memoria do campo ---- */
void mg_ee_field_keep(uint8_t *w){ memcpy(w + 0xf120, w + 0x520, 0x6e0); }
void mg_ee_field_restore(uint8_t *w){ memcpy(w + 0x520, w + 0xf120, 0x6e0); }
void mg_ee_page_save(uint8_t *w){ memcpy(w + 0xa00, w, 0x100); }
void mg_ee_page_restore(uint8_t *w){ memcpy(w, w + 0xa00, 0x100); }
void mg_ee_battle(uint8_t *w, const uint8_t *rom){ (void)rom; mg_c0_module(w, 0xc20000); }

/* ---- a chegada ---- */
void mg_ee_console_setup(uint8_t *w){
    static const uint8_t FIRST[][2] = {
        {0x01, 0x03}, {0x02, 0x00}, {0x03, 0x00}, {0x05, 0x07}, {0x06, 0x00}, {0x07, 0x40}, {0x08, 0x45}, {0x09, 0x4c}, {0x0a, 0x00}, {0x0b, 0x55}, {0x0c, 0x00}, {0x11, 0x00}, {0x11, 0x00},
        {0x12, 0x00}, {0x12, 0x00}, {0x15, 0x80}, {0x1a, 0x00}, {0x23, 0x33}, {0x24, 0x00}, {0x25, 0x33}, {0x26, 0x08}, {0x27, 0xf7}, {0x28, 0x00}, {0x29, 0x00}, {0x2a, 0x00}, {0x2b, 0x00},
        {0x2c, 0x13}, {0x2d, 0x10}, {0x2e, 0x13}, {0x2f, 0x10}, {0x30, 0x02}, {0x31, 0x23}, {0x32, 0xe0}, {0x33, 0x00}
    };
    unsigned i;
    mg_hw_out(0x420c, 0);
    for(i = 0; i < sizeof FIRST / sizeof *FIRST; i++) mg_hw_out((uint16_t)(0x2100 + FIRST[i][0]), FIRST[i][1]);
    mg_hw_out(0x4200, 0);
    mg_hw_out(0x4201, 0xff);
    for(i = 0x4207; i <= 0x420c; i++) mg_hw_out((uint16_t)i, 0);
    memset(w + THINGS, 0, 0x180);
    memset(w + 0x19, 0, 0xe7);
}
static void play(uint8_t *w){ mg_hw_out(MG_HW_SOUND, w[0x1300]); }
/* A musica de cada mundo, com ou sem a nave voltar a voar; as cenas podem pedir que a atual continue. */
static void music(uint8_t *w, const uint8_t *rom, unsigned table){
    w[0x1300] = 0x10;
    w[0x1302] = 0xff;
    if(w[0x1eb9] & 0x10) w[0x1301] = w[0x1f80];
    else w[0x1f80] = w[0x1301] = w[FOUND] & 8 ? 0x19 : rom[EE(table) + 2 * (w[WORLD] & 3) + (w[FOUND] & 1)];
    play(w);
}
static void world_colors(uint8_t *w, const uint8_t *rom){
    memcpy(w + 0xe000, rom + (w[WORLD] ? 0x12ed00 : 0x12ec00), 0x100);
    memcpy(w + 0xe100, rom + (w[WORLD] ? 0x12ef00 : 0x12ee00), 0x100);
}
/* O mar em volta do continente flutuante muda de cor depois que ele cai. */
void mg_ee_sea_colors(uint8_t *w){
    unsigned i;
    if(w[WORLD] || !(w[0x1e93] & 0x40)) return;
    for(i = 0; i < 3; i++) memcpy(w + 0xe1ac + 2 * i, w + 0xe1a2, 2);
}
static void sky_art(uint8_t *w, const uint8_t *rom){
    mg_ee_unpack_to(w, rom, 0xb206, 0x2000); mg_ee_send_sky();
    mg_ee_unpack_to(w, rom, 0xb209, 0x2000); mg_ee_send_sky_map();
}
static unsigned by_world(const uint8_t *w, unsigned first, unsigned second){ return w[WORLD] ? second : first; }
static void piece_art(uint8_t *w, const uint8_t *rom, unsigned who, unsigned last){
    mg_ee_unpack_to(w, rom, 0xb242, 0x2000);
    mg_ee_unpack_to(w, rom, who, 0x2800);
    mg_ee_unpack_to(w, rom, by_world(w, 0xb24b, 0xb24e), 0x4000);
    mg_ee_sea_colors(w);
    mg_ee_unpack_to(w, rom, last, 0x4800);
    mg_ee_send_pieces();
}
static void ground_art(uint8_t *w, const uint8_t *rom){
    if(w[ARGS] & 8) w[ARGS] &= 0xf7;                                           /* ainda na memoria */
    else {
        mg_ee_unpack_to(w, rom, by_world(w, 0xb212, 0xb21e), 0x6f50);
        mg_ee_ground_art(w);
        mg_ee_water_start(w);
    }
}
static void ground_map(uint8_t *w, const uint8_t *rom){
    if(w[ARGS] & 4) w[ARGS] &= 0xfb;
    else {
        pointer(w, rom, by_world(w, 0xb20f, 0xb224));
        unpack_now(w, rom, 0, 0x7f);
        mg_ee_map_changes(w, rom);
    }
    mg_ee_ground_all(w);
}
/* O que a historia mudou no mapa: cada mudanca tem o seu bit e um retangulo de casas. */
void mg_ee_map_changes(uint8_t *w, const uint8_t *rom){
    const uint8_t *list;
    unsigned at = 3 * w[WORLD] & 0xff, y = 0, bank;
    memcpy(w + 0x6a, rom + EE(0xb260) + at, 3);
    bank = (w[0x6c] & 0x3fu) << 16;
    list = rom + bank + rd16(w + 0x6a);
    wr16(w + 0x66, rd16(rom + EE(0xb263) + at) - rd16(rom + EE(0xb260) + at));
    do {
        unsigned v = rd16(list + y), x, i;
        const uint8_t *tiles;
        y += 2;
        wr16(w + 0x5a, v);
        wr16(w + 0x5c, rd16(rom + EE(0x7cfa) + (v & 7)));
        if(w[0x1e80 + (v >> 3 & 0xfff)] & w[0x5c]){
            tiles = rom + bank + ((rd16(list + y) + rd16(rom + EE(0xb260))) & 0xffff);
            x = rd16(tiles);
            w[0x68] = tiles[2] >> 4;
            w[0x69] = tiles[2] & 15;
            for(tiles += 3; w[0x69]; w[0x69]--, x = (x + 0x100) & 0xffff){
                wr16(w + 0x60, x);
                for(i = 0; i < w[0x68]; i++) w[HIGH + ((x + i) & 0xffff)] = *tiles++;
                w[0x5e] = 0;
            }
        }
        y += 2;
    } while(y != rd16(w + 0x66));
}
static void place_from_field(uint8_t *w, unsigned more){
    unsigned at = rd16(w + 0x1f60);
    wr16(w + AT_Y, (at >> 4 & 0xff0) + more);
    wr16(w + AT_X, (at << 4 & 0xff0) + more);
}
static void window(uint8_t *w, unsigned y){ w[0x7b] = 0x80; w[0x7d] = (uint8_t)y; }
static void to_ship(uint8_t *w, const uint8_t *rom){
    vectors(w, 0xa509, w[MODE] == 2 ? 0xa6cf : 0xa6b7);
    mg_ee_ship_start(w, rom);
}
/* As cores dos personagens, oito conjuntos de 32 bytes. */
static const uint8_t *people_colors(const uint8_t *w, const uint8_t *rom){ return rom + 0x268000 + 0x20 * (w[0x11fc] & 7); }
void mg_ee_load_ship(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_hw_out(0x2100, 0x80);
    mg_ee_console_setup(w);
    w[FOUND] &= 0xf7;
    if(w[ARGS] & 2) mg_ee_page_restore(w);
    else { mg_ee_field_keep(w); place_from_field(w, 0); window(w, 0xd0); }
    w[TASKS] = 1;
    w[MODE] = 1;
    w[0xb652] = 1;
    music(w, rom, 0x8389);
    world_colors(w, rom);
    sky_art(w, rom);
    piece_art(w, rom, by_world(w, 0xb20c, 0xb251), 0xb245);
    ground_art(w, rom);
    ground_map(w, rom);
    w[0x1f6d] = (uint8_t)(w[0x1f6d] + 3);
    for(i = 0; i < 4; i++){                                                    /* onde Doom Gaze pode estar */
        unsigned x = (w[0x1f6d] + i) & 0xff;
        wr16(w + 0xb00 + 4 * i, rom[CHANCE + x] & 0x3f);
        wr16(w + 0xb02 + 4 * i, rom[CHANCE + ((x + 1) & 0xff)] >> 2);
    }
    to_ship(w, rom);
}
void mg_ee_load_chocobo(uint8_t *w, const uint8_t *rom){
    unsigned at, y;
    const uint8_t *art;
    mg_hw_out(0x2100, 0x80);
    mg_ee_field_keep(w);
    mg_ee_console_setup(w);
    music(w, rom, 0x838d);
    wr16(w + 0x11f2, ((w[WORLD + 1] & 0x60) >> 4) * 45u * 2 | 0x8000);
    wr16(w + 0x11f4, 0);
    place_from_field(w, 8);
    world_colors(w, rom);
    sky_art(w, rom);
    piece_art(w, rom, 0xb230, 0xb248);
    ground_art(w, rom);
    ground_map(w, rom);
    w[TASKS] = 2;
    w[MODE] = 2;
    window(w, 0xd0);
    at = w[0x11fb] * 0x16a0u + 0xd50180;                                       /* quem vai montado */
    wr16(w + 0x6a, at & 0xffff);
    w[0x6c] = (uint8_t)(at >> 16);
    art = rom + (at & 0x3fffff);
    mg_hw_out(0x2115, 0x80);
    mg_hw_out16(0x2116, 0x6ac0);
    for(y = 0; y < 0x40; y += 2) mg_hw_out16(0x2118, rd16(art + y));
    mg_hw_out16(0x2116, 0x6bc0);
    for(y = 0xc0; y < 0x100; y += 2) mg_hw_out16(0x2118, rd16(art + y));
    memcpy(w + 0xe140, people_colors(w, rom), 0x20);
    to_ship(w, rom);
}
void mg_ee_load_walking(uint8_t *w, const uint8_t *rom){
    mg_hw_out(0x2100, 0x80);
    mg_ee_field_keep(w);
    mg_ee_console_setup(w);
    music(w, rom, 0x8391);
    wr16(w + 0x08, 0);
    w[0xe0] = w[0x1f60];
    w[0xe2] = w[0x1f61];
    wr16(w + AT_X, rd16(w + 0xdf) >> 4);
    wr16(w + AT_Y, rd16(w + 0xe1) >> 4);
    world_colors(w, rom);
    piece_art(w, rom, by_world(w, 0xb20c, 0xb251), 0xb245);
    ground_art(w, rom);
    ground_map(w, rom);
    memcpy(w + 0xe120, w + 0xe100, 0x20);
    w[0xe140] = w[0xe120];                                                     /* o original copia um byte a mais */
    memcpy(w + 0xf4, w + WORLD, 2);
    w[FACING] = w[0x1f68];
    w[0xf7] = rom[EE(0x4842) + (uint8_t)(w[FACING] << 2)];
    w[TASKS] = 3;
    w[MODE] = 3;
    window(w, 0x70);
    vectors(w, 0xa728, 0xa93a);
    mg_ee_walk_start(w, rom);
}
void mg_ee_load_trench(uint8_t *w, const uint8_t *rom){
    unsigned half;
    mg_hw_out(0x2100, 0x80);
    mg_ee_console_setup(w);
    w[HEADING] = w[HEADING + 1] = 0;
    if(w[ARGS] & 2){ mg_ee_page_restore(w); w[AT_X] = (uint8_t)(w[AT_X] - 5); } else mg_ee_field_keep(w);
    w[0x1300] = 0x10;
    w[0x1301] = rom[EE(0x8395)];
    w[0x1302] = 0xff;
    play(w);
    memcpy(w + 0x6a, rom + EE(0xb21b), 3);
    mg_ee_colors_fetch(w);
    mg_ee_unpack_to(w, rom, 0xb20c, 0x2000);
    mg_ee_send_pieces();
    mg_ee_unpack_to(w, rom, 0xb215, 0xa000);
    mg_ee_trench_art(w, rom);
    wr16(w + 0x6a, 0xdd00);
    w[0x6c] = 0xd8;
    mg_ee_send_trench_lines(w);
    mg_ee_send_plain(w);
    mg_hw_out16(0x4300, 0x1808);
    mg_hw_out16(0x4302, 0x58);
    mg_hw_out(0x4304, 0);
    mg_hw_out16(0x4305, 0x4000);
    w[0x58] = 0;
    mg_hw_out(0x2115, 0);
    mg_hw_out16(0x2116, 0);
    mg_hw_out(0x420b, 1);
    half = rd16(w + 0x36) & 0x20;
    wr16(w + 0x58, half);
    mg_ee_trench_next(w, rom);
    wr16(w + 0x58, 0x20 - half);
    mg_ee_trench_next(w, rom);
    vectors(w, 0xa94d, 0xaa35);
    mg_ee_trench_start(w);
}
void mg_ee_load_undersea(uint8_t *w, const uint8_t *rom){
    mg_hw_out(0x2100, 0x80);
    mg_ee_console_setup(w);
    if(w[ARGS] & 2){ mg_ee_page_restore(w); w[LIGHT] = 0; w[LIGHT_GOAL] = 15; }
    else { mg_ee_field_keep(w); place_from_field(w, 0); window(w, 0xd0); }
    w[TASKS] = 4;
    w[MODE] = 4;
    if(!(w[0x1eb9] & 0x10)){
        w[0x1300] = 0x10;
        w[0x1f80] = w[0x1301] = rom[EE(0x8397) + (w[FOUND] & 1)];
        w[0x1302] = 0xff;
        play(w);
    }
    mg_hw_out(0x2131, 0xa3);
    w[0x2000] = w[0x2001] = 0;
    send(0x5000, 0x1809, 0x2000, 0x7e, 0x4000);
    send(0x4400, 0x1809, 0x2000, 0x7e, 0x1000);
    mg_ee_unpack_at(w, rom, 0xe6ba, 0xe000);
    mg_ee_unpack_to(w, rom, 0xb242, 0x2000);
    mg_ee_unpack_to(w, rom, 0xb20c, 0x2800);
    mg_ee_unpack_to(w, rom, 0xb245, 0x4800);
    mg_ee_send_pieces();
    mg_ee_unpack_to(w, rom, 0xb22a, 0x6f50);
    mg_ee_ground_art(w);
    pointer(w, rom, 0xb227);
    unpack_now(w, rom, 0, 0x7f);
    mg_ee_ground_all_small(w);
    to_ship(w, rom);
}
/* A arte do mundo em ruinas entra no lugar da comum. */
void mg_ee_scene_ruined_sky(uint8_t *w, const uint8_t *rom){
    mg_hw_out(0x4200, 0);
    mg_hw_out(0x420c, 0);
    mg_hw_out(0x2100, 0x80);
    mg_ee_unpack_to(w, rom, 0xb251, 0x2000);
    send(0x6400, 0x1801, 0x2000, 0x7e, 0x1800);
    memcpy(w + 0xe100, rom + 0x12ef00, 0x20);
    mg_hw_out(0x4200, 0xb1);
    w[FRAME_DONE] = 0;
    mg_ee_wait(w, rom);
}
/* A nave cai ao longe, vista de quem abre a historia do mundo em ruinas. */
void mg_ee_opening(uint8_t *w, const uint8_t *rom){
    mg_c0_module(w, 0xc30018);
    mg_hw_out(0x2100, 0x80);
    mg_ee_console_setup(w);
    mg_ee_field_keep(w);
    window(w, 0xd0);
    memcpy(w + 0xe100, rom + 0x12ef00, 0x100);
    memcpy(w + 0xe140, w + 0xe1c0, 0x20);
    pointer(w, rom, 0xb254);
    memcpy(w + 0xe000, rom + ((rd16(w + 0xd2) | (unsigned)w[0xd4] << 16) & 0x3fffff), 0x100);
    wr16(w + 0xe000, 0);
    memcpy(w + 0xe120, w + 0xe100, 0x20);
    mg_ee_unpack_to(w, rom, 0xb251, 0x2800);
    mg_ee_unpack_to(w, rom, 0xb245, 0x4800);
    mg_ee_send_pieces();
    vectors(w, 0xab4d, 0);
    mg_ee_scene_glide(w, rom);
}
/* Escolhe como se anda, conforme o que o campo ou o roteiro pediu. */
void mg_ee_load_again(uint8_t *w, const uint8_t *rom){
    if((rd16(w + WORLD) & 0x1ff) == 2) mg_ee_load_undersea(w, rom);
    else if(!(w[0x11fa] & 3)) mg_ee_load_walking(w, rom);
    else if((w[0x11fa] & 3) == 2) mg_ee_load_chocobo(w, rom);
    else mg_ee_load_ship(w, rom);
}
void mg_ee_load(uint8_t *w, const uint8_t *rom){
    w[ARGS] &= 0xfd;
    memset(w + 4, 0, 12);
    if((rd16(w + WORLD) & 0x1ff) != 2){
        w[0x1f68] = w[0x1f68] & 0x80 ? w[0x1f68] & 0x7f : w[0x1f65] >> 4 & 3;
        if(w[0x11f3] & 0x80){ mg_ee_load_ship(w, rom); return; }
    }
    mg_ee_load_again(w, rom);
}
