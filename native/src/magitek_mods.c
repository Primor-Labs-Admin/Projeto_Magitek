/* As regras dos mods do programa, em C. Ver magitek_mods.h. */
#include <stddef.h>
#include <string.h>
#include "magitek_mods.h"

#define RUN_ALWAYS 0x04e2du
#define DODGE      0x2233fu
#define REWARDS    0x25de2u
#define ESPERS     0x20edeu

/* Trocas inteiras, pela soma CRC-32 dos bytes. `mod` junta as que so valem juntas. */
static const struct { uint8_t mod; uint16_t size; uint32_t at, crc; } known[] = {
    { 1,   2, RUN_ALWAYS, 0xa59702ffu },
    { 2,   3, DODGE, 0xc41a771cu }, { 2, 8, 0x2fae0u, 0x245877b9u },
    { 3,   3, REWARDS, 0x7ea12a48u }, { 3, 16, 0x2fab0u, 0x5d8c99b2u },
    { 4,   3, REWARDS, 0x7ea12a48u }, { 4, 28, 0x2fab0u, 0xa7e28e76u },
    { 5,   5, ESPERS, 0x6d13f183u }, { 5, 916, 0x3f091u, 0x3e135662u }, { 5, 15, 0x2faf0u, 0xe2450e41u },
    { 5,   3, 0x25e6fu, 0x4601ef45u }, { 5, 3, 0x2322eu, 0x8ed8654du }, { 5, 5, 0x32930u, 0xbf097f21u },
    { 5,   3, 0x358ceu, 0x64c643c7u }, { 5, 1, 0x0bb1fu, 0xa4deae1du },
};
#define KNOWN (sizeof known / sizeof *known)

static uint32_t crc32(const uint8_t *d, unsigned n){
    uint32_t c = ~0u;
    while(n--){ int k; c ^= *d++; for(k = 0; k < 8; k++) c = c >> 1 ^ (0xedb88320u & (0u - (c & 1))); }
    return ~c;
}
static int whole(const uint8_t *rom, uint8_t mod){
    unsigned i;
    for(i = 0; i < KNOWN; i++) if(known[i].mod == mod && crc32(rom + known[i].at, known[i].size) != known[i].crc) return 0;
    return 1;
}
int mg_mods_known(const uint8_t *rom, uint32_t at){
    unsigned i;
    for(i = 0; i < KNOWN; i++) if(at >= known[i].at && at < known[i].at + known[i].size && whole(rom, known[i].mod)) return 1;
    return 0;
}

int mg_mod_run_always(const uint8_t *rom){ return rom[RUN_ALWAYS] == 0xea; }
int mg_mod_dodge(const uint8_t *rom){ return rom[DODGE] == 0x20; }
unsigned mg_mod_rewards(const uint8_t *rom){ return rom[REWARDS] != 0x20 ? 0 : rom[0x2fab0u + 12] == 0x0e ? 2 : 1; }

/* ---- evolucao dos espers ---- */
#define POINTS   0x1e1du                                                   /* 27: um por esper, 0 a 100 */
#define CHOICES  0x1e70u                                                   /* niveis 2, 3 e 4, 32 bits cada: 1 = segunda casa */
#define MARK     0x1e7cu
#define N_ESPERS 27
#define TOP      100
#define TABLE    0x3f808u                                                  /* depois de "ARVORE01" */
#define STEPS    (TABLE)                                                   /* 5: pontos para cada nivel */
#define GROWTH   (STEPS + 5)                                               /* 14 x 4: dezesseis avos de ponto por nivel */
#define INDEX    (GROWTH + 56)                                             /* 27: qual arvore, FF = nenhuma */
#define TREES    (INDEX + 27)                                              /* 8 casas x 2 efeitos x (tipo, valor) */

int mg_mod_espers(const uint8_t *rom){ return rom[ESPERS] == 0x22 && !memcmp(rom + 0x3f800u, "ARVORE01", 8); }

/* Sem a marca (save antigo ou jogo novo) ninguem tem ponto nenhum. */
static void marked(uint8_t *w){
    if(!memcmp(w + MARK, "ESP", 3)) return;
    memset(w + POINTS, 0, N_ESPERS);
    memset(w + CHOICES, 0, 12);
    memcpy(w + MARK, "ESP", 3);
}
typedef struct { const uint8_t *tree; unsigned level, second; } Esper;     /* nivel de 0 a 4; `second`: bit por nivel escolhido */
static int esper_find(uint8_t *w, const uint8_t *rom, uint8_t id, Esper *e){
    unsigned i;
    if(id >= N_ESPERS) return 0;
    marked(w);
    if(rom[INDEX + id] == 0xff) return 0;
    e->tree = rom + TREES + 32u * rom[INDEX + id];
    e->level = e->second = 0;
    while(e->level < 4 && w[POINTS + id] >= rom[STEPS + 1 + e->level]) e->level++;
    for(i = 0; i < 3; i++) if(w[CHOICES + 4 * i + (id >> 3)] >> (id & 7) & 1) e->second |= 1u << i;
    return 1;
}
/* Os efeitos ligados, dois por casa; devolve quantos. */
static unsigned effects(const Esper *e, const uint8_t *to[10]){
    unsigned lv, n = 0;
    for(lv = 0; lv <= e->level; lv++){
        const uint8_t *home = e->tree + 4 * (!lv ? 0 : lv == 4 ? 7 : 2 * lv - 1 + (e->second >> (lv - 1) & 1));
        to[n++] = home; to[n++] = home + 2;
    }
    return n;
}

void mg_mod_esper_sheet(uint8_t *w, const uint8_t *rom, unsigned sheet){
    const uint8_t *c = w + sheet, *effect[10];
    Esper e;
    unsigned i, n;
    if(c[0] < 14) for(i = 0; i < 4; i++){
        uint8_t v = (uint8_t)(rom[0x2d7ca6u + 22u * c[0] + i] + (rom[GROWTH + 4u * c[0] + i] * (unsigned)c[8] >> 4));
        w[0x11a6 - 2 * i] = v > 0x80 ? 0x80 : v;
    }
    if(!esper_find(w, rom, c[0x1e], &e)) return;
    for(i = 0, n = effects(&e, effect); i < n; i++){
        unsigned kind = effect[i][0], at = 0x11a0 + (kind & 0x3f), v;
        if(!kind || kind >= 0xc0) continue;
        if(kind & 0x80){ w[at] |= effect[i][1]; continue; }
        v = (w[at] | (unsigned)w[at + 1] << 8) + effect[i][1];
        w[at] = (uint8_t)v; w[at + 1] = (uint8_t)(v >> 8);
    }
}
void mg_mod_esper_points(uint8_t *w, uint8_t esper, uint8_t points){
    unsigned v;
    if(esper >= N_ESPERS) return;
    marked(w);
    v = w[POINTS + esper] + (unsigned)points;
    w[POINTS + esper] = v > TOP ? TOP : (uint8_t)v;
}
void mg_mod_esper_damage(uint8_t *w, const uint8_t *rom, uint8_t x){
    const uint8_t *effect[10];
    unsigned i, n, more = 0, damage = w[0x11b0] | (unsigned)w[0x11b1] << 8, heals = w[0x11a4] & 1;
    Esper e;
    if(x >= 8 || !esper_find(w, rom, w[0x161eu + (w[0x3010 + x] | (unsigned)w[0x3011 + x] << 8)], &e)) return;
    for(i = 0, n = effects(&e, effect); i < n; i++) switch(effect[i][0]){
        case 0xc1: if(!heals && !(w[0x11a3] & 0x80) && w[0x11a2] & 1) more += effect[i][1]; break; /* golpe fisico, oitavos */
        case 0xc2: if(heals) more += effect[i][1]; break;                  /* cura, oitavos */
        case 0xc3: if(!heals && w[0x11a1] & effect[i][1]) more += 2; break; /* elemento: um quarto */
    }
    damage += (damage >> 3) * more;
    if(damage > 0xffff) damage = 0xffff;
    w[0x11b0] = (uint8_t)damage; w[0x11b1] = (uint8_t)(damage >> 8);
}
int mg_mod_esper_choose(uint8_t *w, const uint8_t *rom, uint8_t esper, uint8_t row){
    Esper e;
    if(!esper_find(w, rom, esper, &e) || e.level < row) return 0;
    w[CHOICES + 4u * (row - 1u) + (esper >> 3)] ^= (uint8_t)(1u << (esper & 7));
    return 1;
}
