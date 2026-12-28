/* Confere o programa de som em C (magitek_spc.c) com o que o da ROM fez, sem chip nem jogo: os mesmos pedidos e o mesmo
 * relogio, e a cada volta do laco principal a memoria e as escritas nos registradores entram num resumo. O resumo de cada
 * musica tem de ser o gravado em tests/gabaritos/som.txt, enquanto o programa original ainda rodava aqui.
 *   confere_som ROM toca VOLTAS [GABARITO]     musicas da ROM, uma por uma, com efeitos e pedidos sorteados por cima
 *   confere_som ROM sorteia VEZES [GABARITO]   musicas inventadas: todos os comandos, com argumentos ao acaso
 * Sem GABARITO, so escreve os resumos: os de outro commit servem de referencia. Com VOLTA=N no ambiente escreve tambem o
 * resumo de cada volta da musica N, para achar onde uma mudanca comeca.
 * Montar: cc -O2 -Inative/include tools/descomp/confere_som.c native/src/magitek_spc.c -o confere_som */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "magitek_spc.h"
#define LOG 200000
typedef struct { uint8_t m[65536], ports[4], late[4], chip[128], at, ticks, control; const uint8_t *feed; unsigned left, due, n; uint32_t log[LOG]; } Side;
static Side S; static MgSpc c; static uint8_t *rom; static unsigned long steps, turns, last_turn;     /* last_turn: a volta em que o proprio original se prendeu, nesta musica; 0 se nenhuma */
static uint64_t sum; static int number;
static uint32_t seed = 1;
static unsigned rnd(unsigned n){ seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed % n; }
/* A CPU, durante um envio: poe quatro portas de cada vez, e as seguintes pouco depois de o som responder. */
static void feed(Side *s){ if(s->left){ memcpy(s->ports, s->feed, 4); s->feed += 4; s->left--; } }
static uint8_t get(Side *s, uint16_t a){
    uint8_t v;
    if(a == 0xf2) return s->at;
    if(a == 0xf3) return s->chip[s->at & 127];
    if(a == 0xf4 && s->due && !--s->due) feed(s);
    if(a >= 0xf4 && a <= 0xf7) return s->ports[a - 0xf4];
    if(a == 0xfd){                                                         /* `late`: o pedido chega no meio do passo */
        v = s->ticks; s->ticks = 0;
        if(v && s->late[0]){ memcpy(s->ports, s->late, 4); s->late[0] = 0; }
        return v;
    }
    if(a == 0xfe) return 1;
    return a >= 0xf0 && a < 0x100 ? 0 : s->m[a];
}
static void set(Side *s, uint16_t a, uint8_t v){
    if(a >= 0xf0 && a < 0x100){
        if(a == 0xf2) s->at = v;
        else if(s->n < LOG) s->log[s->n++] = (uint32_t)(a == 0xf3 ? s->at : 0) << 16 | (a & 0xffu) << 8 | v;
        if(a == 0xf3 && s->at < 128) s->chip[s->at] = v;
        if(a == 0xf1){ if(v & 16) s->ports[0] = s->ports[1] = 0; if(v & 32) s->ports[2] = s->ports[3] = 0; }
        if(a == 0xf4 && s->left && v) s->due = 6;
    }
    s->m[a] = v;
}
static uint8_t c_get(void *u, uint16_t a){ (void)u; return get(&S, a); }
static void c_set(void *u, uint16_t a, uint8_t v){ (void)u; set(&S, a, v); }
static void add(const void *d, size_t n){ const uint8_t *p = d; uint64_t v; for(; n >= 8; n -= 8, p += 8){ memcpy(&v, p, 8); sum = (sum ^ v) * 0x9e3779b97f4a7c15u; sum ^= sum >> 32; } while(n--) sum = (sum ^ *p++) * 0x9e3779b97f4a7c15u; }
static void add_turn(void){                                                /* tudo menos a pilha e os registradores */
    static int show = -2; if(show == -2) show = getenv("VOLTA") ? atoi(getenv("VOLTA")) : -1;
    add(&S.n, sizeof S.n); add(S.log, S.n * sizeof *S.log); add(S.m, 0xf0); add(S.m + 0x100, 0xc0); add(S.m + 0x200, sizeof S.m - 0x200); add(S.ports, 4);
    if(show == number) printf("  volta %lu: %016llx\n", turns, (unsigned long long)sum);
}
static int both(const uint8_t *data, unsigned left){
    unsigned i;
    if(last_turn && turns + 1 == last_turn) return -1;
    S.n = 0; S.feed = data; S.left = left; S.due = 0;
    for(i = 0; i < 1000000; i++){ mg_spc_run(&c); if(mg_spc_idle(&c) && !S.ports[0] && !S.ticks) break; }
    if(i == 1000000) return -1;
    steps++; turns++; add_turn();
    return 0;
}
static unsigned r16(unsigned a){ return rom[a] | (unsigned)rom[a + 1] << 8; }
static void ask(unsigned a, unsigned b, unsigned d, unsigned e){ uint8_t p[4] = { (uint8_t)a, (uint8_t)b, (uint8_t)d, (uint8_t)e }; memcpy(S.ports, p, 4); }
static void tick(unsigned v){ S.ticks = (uint8_t)v; }
static void start(void){                                                   /* o programa e as tabelas, e o comeco */
    unsigned x, i;
    memset(&S, 0, sizeof S);
    for(x = 0; x < 12; x += 2){ unsigned at = 0x50000 + r16(0x50010 + x); memcpy(S.m + r16(0x5001c + x), rom + at + 2, r16(at)); }
    mg_spc_boot(&c); for(i = 0; i < 1000 && !mg_spc_idle(&c); i++) mg_spc_run(&c);
    turns = 0; sum = 0; add_turn();
}
static uint8_t list[4 * 40000];
static unsigned blocks;
static void item(unsigned a, unsigned b, unsigned d, unsigned e){ uint8_t *p = list + 4 * blocks++; p[0] = (uint8_t)a; p[1] = (uint8_t)b; p[2] = (uint8_t)d; p[3] = (uint8_t)e; }
/* Envia `size` bytes para `at`, de `kind` em `kind`, como o jogo. */
static void send(unsigned at, const uint8_t *from, unsigned size, unsigned kind){
    unsigned i, n = 1;
    item(0xf0, kind, at, at >> 8);
    for(i = 0; i < size; i += kind, n = n % 0x6f + 1)
        item(n, from[i], kind == 1 ? 0 : from[i + (kind == 3)], from[i + kind - 1]);
}
static int song_go(unsigned how, unsigned id, unsigned volume){
    item(0xf0, 0xf0, 0, 0); 
    ask(how, id, volume, 0); tick(0);
    return both(list, blocks);
}
static int random_request(void){
    static const uint8_t kinds[] = { 0x18, 0x18, 0x18, 0x18, 0x20, 0x20, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x89, 0xf1, 0xf2, 0xf0, 0xf3, 0xf4, 0xf5, 0xf6, 0xfc, 0xfd, 0xff };
    unsigned k = kinds[rnd(sizeof kinds)], a = rnd(256), b = rnd(4) ? rnd(256) : 0;
    if(k == 0x20) k += rnd(16);
    if(rnd(3) == 0) a = 0;
    if(k == 0xf4) a &= rnd(256) & rnd(256);
    if(k == 0xf5) a = rnd(3) == 0;
    if(k == 0xf6) a = rnd(4) == 0;
    if(k == 0xff){ a = 1 + rnd(2); b = rnd(4) == 0; }
    if(k >= 0x80 && k < 0x86) a &= 63;
    if(rnd(2)){ uint8_t p[4] = { (uint8_t)k, (uint8_t)a, (uint8_t)b, 0 }; memcpy(S.late, p, 4); tick(1); }
    else{ ask(k, a, b, 0); if(rnd(2)) tick(1); }
    return both(list, 0);
}
static int play(unsigned many, unsigned often){
    unsigned i, k;
    for(i = 0; i < many; i++){
        if(often && !rnd(often) && random_request()) return -1;
        for(k = 9; k < 128; k += 16) S.chip[k] = (uint8_t)rnd(256);
        tick(1); if(both(list, 0)) return -1;
    }
    return 0;
}
/* A linha de uma musica: voltas, resumo e se o original se prendeu nela. */
static FILE *right; static char line[80];
static void expect(void){ unsigned long n; char end[8] = ""; last_turn = 0; line[0] = 0; if(right && fgets(line, sizeof line, right) && sscanf(line, "%*s %*u %lu %*s %7s", &n, end) == 2 && !strcmp(end, "preso")) last_turn = n + 1; }
static int finish(const char *kind, int r){
    char t[80]; sprintf(t, "%s %d %lu %016llx%s\n", kind, number, turns, (unsigned long long)sum, r ? " preso" : "");
    if(!right){ fputs(t, stdout); return 0; }
    if(!strcmp(t, line)) return 0;
    printf("DIFERENTE: %s  gabarito: %s", t, line); return 1;
}
int main(int n, char **v){
    static uint8_t samples[0x40], data[0x1000]; unsigned id, count, i, k, stuck = 0, bad = 0, many = n > 3 ? (unsigned)atoi(v[3]) : 2000; FILE *f = n > 2 ? fopen(v[1], "rb") : NULL; int r;
    rom = malloc(0x300000);
    if(!f || fread(rom, 1, 0x300000, f) != 0x300000){ puts("uso: confere_som ROM toca|sorteia N [GABARITO]"); return 2; }
    fclose(f);
    if(n > 4){ right = fopen(v[4], "r"); if(!right){ perror(v[4]); return 2; } while(fgets(line, sizeof line, right)) if(!strncmp(line, "--", 2) && strstr(line, v[2]) && (unsigned)atoi(strrchr(line, ' ')) == many) break; }
    c.m = S.m; c.in = c_get; c.out = c_set;
    if(!right) printf("-- %s %u\n", v[2], many);
    start();
    if(v[2][0] == 't'){
        count = rom[0x53c5e];
        for(id = 0; id < count; id++){
            unsigned at = 0x53e96 + 3 * id, from = (rom[at] | rom[at + 1] << 8 | (unsigned)rom[at + 2] << 16) - 0xc00000u, size = r16(from);
            number = (int)id; expect(); turns = 0; sum = 0;
            blocks = 0; for(i = 0; i < 0x40; i++) samples[i] = (uint8_t)rnd(256);
            send(0x1b80, samples, 0x40, 2);
            for(i = 0; i < 0x40; i++) samples[i] = (uint8_t)rnd(256);
            send(0x1a20, samples, 0x20, 2); send(0x1c00, rom + from + 2, (size + 1) & ~1u, 2);
            k = rnd(4); r = song_go(k == 0 ? 0x14 : k == 1 ? 0x11 : k == 2 ? 0x15 : 0x10, id, 255) || play(many, 60);
            blocks = 0; send(0x2c00, rom + 0x5205e, 0x400, 1 + rnd(2));    /* os efeitos, em outro lugar e de volta */
            item(0xf0, 7, 0x00, 0x2c); item(1, 0, 0x00, 0xd0); item(2, 0, 0x00, 0x02); item(3, 0, 0x00, 0xd0); item(4, 0, 0x00, 0x2c); item(5, 0, 0x00, 0x02);
            item(0xf0, 0xf0, 0, 0); ask(0xfe, 0, 0, 0); tick(rnd(2)); r = r || both(list, blocks);
            if(!r && rnd(2) && S.m[0x52]){                                 /* luta: guarda a musica, toca outra e volta */
                blocks = 0; r = song_go(0x14, 0xaa, 200) || play(200, rnd(2) * 200);
                blocks = 0; r = r || song_go(0x10, id, 200) || play(300, 60);
            }
            if(finish("musica", r)){ bad = 1; break; }                     /* dali em diante os sorteios sao outros */
        }
    }else for(id = 0; id < many; id++){
        unsigned size = 0x400;
        number = (int)id; expect();
        for(i = 0; i < 0x26; i += 2){ k = i == 0 ? 0 : i == 2 ? 0x26 + size : 0x26 + rnd(size - 40); if(i > 2 && !rnd(8)) k = 0x26 + size; data[i] = (uint8_t)k; data[i + 1] = (uint8_t)(k >> 8); }
        for(i = 0x26; i < 0x26 + size; i++){
            k = rnd(100);
            data[i] = (uint8_t)(k < 45 ? rnd(0xa8) : k < 52 ? 0xa8 + rnd(28) : k < 75 ? 0xc4 + rnd(60) : k < 90 ? rnd(256) : rnd(16));
            if(data[i] >= 0xeb && data[i] < 0xf0 && rnd(5)) data[i] = 0xe2;
            if(id % 3 == 0 && k >= 52 && k < 90){ static const uint8_t loops[] = { 0xe2, 0xe3, 0xe3, 0xf5 }; data[i] = loops[rnd(4)]; }   /* repeticoes dentro de repeticoes */
            if(id % 3 == 0 && i < size && !rnd(60)){                        /* mais fundo que os quatro lugares */
                unsigned deep = 3 + rnd(4), j;
                for(j = 0; j < deep; j++){ data[i++] = 0xe2; data[i++] = (uint8_t)(1 + rnd(2)); }
                data[i++] = 8; if(rnd(2)){ data[i++] = 0xf5; data[i++] = (uint8_t)(1 + rnd(3)); data[i++] = 0x26; data[i++] = 1; }
                for(j = 1; j < deep; j++) data[i++] = 0xe3;
                data[i] = 0xe3;
            }
            if((data[i] == 0xc9 || data[i] == 0xcb) && i < size){ data[++i] = (uint8_t)rnd(3); data[++i] = (uint8_t)rnd(9); data[++i] = (uint8_t)rnd(256); }
            else if(data[i] == 0xe2 && i < size) data[++i] = (uint8_t)rnd(3);
            if(data[i] == 0xf6 || data[i] == 0xf5 || data[i] == 0xfc){ unsigned to = 0x26 + rnd(size); if(i + 4 < 0x26 + size){ if(data[i] == 0xf5) data[++i] = (uint8_t)rnd(4); data[++i] = (uint8_t)to; data[++i] = (uint8_t)(to >> 8); } }
        }
        for(i = 0; i < 0x40; i++) samples[i] = (uint8_t)rnd(256);
        start();
        blocks = 0; send(0x1a80, samples, 0x40, 1 + rnd(2)); send(0x1a00, samples + 3, 0x30, 3); send(0x1c00, data, 0x26 + size, 2);
        r = song_go(rnd(2) ? 0x10 : 0x11, id & 255, rnd(256)) || play(400, 40);
        if(finish("sorteio", r)){ bad = 1; break; }
        stuck += r != 0;
    }
    if(right) printf("%s: %lu voltas; %u sorteios em que o original nao voltou\n", bad ? "DIFERENTE" : "iguais", steps, stuck);
    return bad != 0;
}
