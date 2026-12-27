/* Quinto grupo de rotinas do banco C2: os comandos de batalha (tabela C2:19C7),
 * tanto os do jogador quanto as acoes internas pedidas pelos roteiros. */
#include <string.h>
#include "magitek_c2.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void or16(uint8_t *p, unsigned v){ wr16(p, rd16(p) | v); }
static void and16(uint8_t *p, unsigned v){ wr16(p, rd16(p) & v); }
static uint8_t sat8(unsigned v){ return (uint8_t)(v > 255 ? 255 : v); }
static void clear_bits(uint8_t *p, unsigned v){ *p = (uint8_t)(*p & ~v); }
static void show(uint8_t *w, uint8_t kind, uint8_t value){ mg_c2_gfx_command16(w, (uint16_t)(value << 8 | kind)); }

/* ---- preparo comum ---- */
/* Comando sem ataque proprio: nunca erra e nao causa dano. */
void mg_c2_plain_command(uint8_t *w, const uint8_t *rom, uint8_t command){
    mg_c2_target_rules(w, rom, command, 0);
    w[0x11a4] |= 0x20;
    w[0x11a9] = 0;
    w[0x11af] = 0;
    w[0x11ae] = 0;
}
static void plain(uint8_t *w, const uint8_t *rom){ mg_c2_plain_command(w, rom, w[0x3a7c]); }

/* Golpe com a forca das duas armas somadas. */
void mg_c2_both_weapons(uint8_t *w, const uint8_t *rom, uint8_t x){
    plain(w, rom);
    w[0x11a6] = sat8(w[0x3b68 + x] + w[0x3b69 + x]);
    w[0x11af] = w[0x3b18 + x];
    w[0x11ae] = w[0x3b2c + x];
}
/* $1D-$24: a arma ataca de um jeito especial no salto. */
void mg_c2_jump_weapon(uint8_t *w, uint8_t effect){ if(effect >= 0x1d && effect < 0x25) w[0xbd] = 2; }

/* Conjura $B6 com o comando $B5; `kind` escolhe o texto do nome. */
void mg_c2_cast(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t kind){
    w[0x3412] = kind;
    mg_c2_target_rules(w, rom, w[0xb5], w[0xb6]);
    mg_c2_attacker_init(w, x);
    if(w[0xb5] == 0x0f) w[0x11a5] = 0;
    mg_c2_attack_run(w, rom, x);
}
void mg_c2_command_attack(uint8_t *w, const uint8_t *rom, uint8_t y){
    uint16_t c = mg_c2_attack_command(rom, w[0xb6]);
    w[0xb5] = (uint8_t)c;
    mg_c2_command(w, rom, w[0xb5], y);
}

/* ---- comandos do jogador ---- */
/* Golpe comum de x: 2 golpes (um por mao) ou 8 com a reliquia. */
void mg_c2_fight(uint8_t *w, const uint8_t *rom, uint8_t x){
    w[0x3a70] = w[0x3c58 + x] & 1 ? 7 : 1;
    mg_c2_targets_present(w);
    mg_c2_sync_targets(w);
    w[0xb2] &= 0xfd;
    w[0x3413] = w[0xb5];
    mg_c2_attack_run(w, rom, x);
}
static void umaro_tackle(uint8_t *w, const uint8_t *rom, uint8_t x){
    mg_c2_both_weapons(w, rom, x);
    w[0x11a2] |= 0x20;
    w[0xb2] &= 0xfd;
    w[0xb5] = 0x23;
    mg_c2_attack_run(w, rom, x);
}
/* Arremessa um colega; prefere quem estiver dormindo ou confuso. */
static void umaro_throw(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t set;
    unsigned v;
    int i;
    mg_c2_both_weapons(w, rom, x);
    set = w[0x3018 + x] ^ w[0x3a74];
    for(i = 6; i >= 0; i -= 2){
        if(!(set & w[0x3018 + i])) continue;
        if(w[0x3ef9 + i] & 0x20) set ^= w[0x3018 + i];
        else if(w[0x3ee5 + i] & 0xa0) set = w[0x3018 + i];
    }
    if(!set){ umaro_tackle(w, rom, x); return; }
    x = mg_c2_mask_to_actor(w, mg_c2_rand_target(w, rom, set));
    if(w[0x3ed8 + x] == 0x0a) w[0xb3] &= 0xfd;
    v = w[0x3b68 + x] + w[0x3b69 + x] + (w[0x3ed8 + x] >= 0x0a);
    v = v > 255 ? 255u + w[0x11a6] : v + w[0x11a6];
    w[0x11a6] = sat8(v);
    w[0xb5] = 0x24;
    w[0x11a2] |= 0x20;
    w[0xb2] &= 0xfd;
    w[0xba] |= 1;
    w[0x3dfd + x] |= w[0x3ee5 + x] & 0xa0;
    mg_c2_attack_run(w, rom, x);
}
void mg_c2_umaro_fight(uint8_t *w, const uint8_t *rom, uint8_t y){
    uint8_t set = 0;
    if((w[0x3cd0 + y] == 0xc6 || w[0x3cd1 + y] == 0xc6) && (w[0x3018 + y] ^ w[0x3a74])) set |= 4;
    if(w[0x3cd0 + y] == 0xc5 || w[0x3cd1 + y] == 0xc5) set |= 8;
    w[0xfe] = set;
    switch(mg_c2_rand_weighted(w, rom, (uint8_t)((set | 0x30) << 2), set)){
    case 0: umaro_throw(w, rom, y); break;
    case 1: w[0x3415] = 0; w[0xb6] = 0x54; w[0xb5] = 2; mg_c2_cast(w, rom, y, 0); break;
    case 2: umaro_tackle(w, rom, y); break;
    default: mg_c2_fight(w, rom, y); break;
    }
}
#define CMD(name) static void name(uint8_t *w, const uint8_t *rom, uint8_t y)
CMD(cmd_strike){ if(y < 8 && w[0x3ed8 + y] == 0x0d) mg_c2_umaro_fight(w, rom, y); else mg_c2_fight(w, rom, y); }
/* Lutar; quem esta quase morto tem 1 chance em 16 de um ataque desesperado. */
CMD(cmd_fight){
    uint8_t who = w[0x3ed8 + y];
    if(y >= 8 || w[0x3a3f] < 3 || !(w[0x3ee5 + y] & 2) || (w[0x3ee5 + y] & 0x24) || (w[0x3ee4 + y] & 0x12)
       || !w[0xb9] || (mg_c2_rand(w, rom) & 15)){ cmd_strike(w, rom, y); return; }
    if(w[0x3f2f] & w[0x3018 + y]){ cmd_strike(w, rom, y); return; }
    w[0x3f2f] |= w[0x3018 + y];
    if(who != 0x0c && who >= 0x0b){ cmd_strike(w, rom, y); return; }
    w[0xb6] = (uint8_t)(who == 0x0c ? 0xfb : 0xf0 | who);
    w[0xb0] &= 0xef;
    w[0xb5] = 2;
    mg_c2_cast(w, rom, y, 0);
}
/* Itens (01), ferramentas (09) e arremesso (08). */
static void use_item(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t command = w[0xb5], what = w[0x3a7d];
    int i, plain_item;
    if(command == 1) plain_item = what >= 0xe6;
    else { for(i = 4; i >= 0 && what != rom[0x22778u + i]; i--) {} plain_item = i < 0; }
    w[0x3412] = 1;
    mg_c2_target_rules(w, rom, command, what);
    if(!(w[0xb1] & 0x10)) w[0x32f4 + x] = 0xff;
    w[0xb1] &= 0xef;
    w[0x3a8c] |= w[0x3018 + x];
    if(plain_item){
        mg_c2_item_effect(w, rom, w[0x3411], x, w[0xb5] >= 2);
        if(!(w[0x11aa] & 0xc2)){
            and16(w + 0xb8, rd16(w + 0x3a74) | rd16(w + 0x3a42));
            w[0xb3] &= 0xfb;
        }
    } else {                                                  /* o objeto conjura uma magia */
        if(w[0xb5] == 1){ w[0xb5] = 2; w[0xb6] = w[0x3410]; }
        w[0xbd] = 0;
        mg_c2_attacker_init(w, x);
        w[0x11a3] |= 2;
        w[0x11a4] |= 0x20;
        w[0xba] &= 0xf7;
        w[0x11a5] = 0;
    }
    mg_c2_attack_run(w, rom, x);
}
CMD(cmd_item){ w[0x3414] = 0; w[0xb3] &= 0x7f; use_item(w, rom, y); }
CMD(cmd_throw){ w[0xbd] = 2; w[0xb3] &= 0xef; use_item(w, rom, y); }
CMD(cmd_tools){ w[0xb6] = (uint8_t)(w[0xb6] - 0xa3); use_item(w, rom, y); }
CMD(cmd_magic){
    if(y < 8 && !w[0x3ed8 + y]){
        uint8_t first = w[0x3ebc] & 2;
        w[0x3ebc] &= 0xfd;
        if(first){ mg_c2_action_immediate(w, rom, 0x23, 6); w[0x11a4] |= 0x20; }
    }
    mg_c2_cast(w, rom, y, 0);
}
CMD(cmd_plain_cast){ mg_c2_cast(w, rom, y, 0); }
CMD(cmd_esper){ mg_c2_cast(w, rom, y, 2); }
CMD(cmd_lore_02){ w[0xb6] = 0x82; mg_c2_cast(w, rom, y, 5); }
CMD(cmd_lore_2e){ w[0xb6] = 0x2e; mg_c2_cast(w, rom, y, 5); }
CMD(cmd_magitek){
    w[0xb0] &= 0xef;
    if(w[0xb6] == 0x94){ mg_c2_cast(w, rom, y, 7); return; }
    if(w[0xb6] < 0x51){ cmd_esper(w, rom, y); return; }
    if(w[0xb6] == 0xfe) w[0x3401] = 7;
    cmd_magic(w, rom, y);
}
/* Forma de esper: um lado coloca o estado $08, o outro retira. */
static void morph(uint8_t *w, const uint8_t *rom, uint8_t x, int on){
    plain(w, rom);
    w[0x11ad] = 8;
    if(!on) w[0x11a4] |= 4;
    mg_c2_attack_self(w, rom, x);
}
static void refused(uint8_t *w, uint8_t y){ show(w, 0x0e, y >> 1); }
CMD(cmd_morph){ morph(w, rom, y, 1); }
CMD(cmd_revert){ if(w[0x3ef9 + y] & 8) morph(w, rom, y, 0); else refused(w, y); }
CMD(cmd_steal){ plain(w, rom); w[0x11a9] = 0xa4; mg_c2_attack_run(w, rom, y); }
CMD(cmd_bushido){
    uint8_t attack = w[0xb6];
    w[0xb6] = (uint8_t)(attack - 0x55);
    mg_c2_target_rules(w, rom, w[0xb5], attack);
    mg_c2_attacker_init(w, y);
    if(w[0xb6] == 1){
        w[0x3e4c + y] ^= 1;
        if(w[0x3e4c + y] & 1){                                /* so se prepara para revidar */
            w[0xb6] = 0x80;
            w[0x11a6] = 0;
            w[0x11a4] |= 0x20;
            w[0x11a2] &= 0xfe;
            mg_c2_attack_run(w, rom, y);
            return;
        }
        w[0xb0] &= 0xef;
    }
    w[0x3412] = 4;
    mg_c2_attack_run(w, rom, y);
}
CMD(cmd_blitz){
    uint8_t attack = w[0xb6];
    if(attack & 0x80){ w[0xb3] &= 0xfe; w[0x3401] = 0x43; attack = 0x5d; }     /* botoes errados */
    else w[0x3412] = 8;
    w[0xb6] = (uint8_t)(attack - 0x5d);
    mg_c2_target_rules(w, rom, w[0xb5], attack);
    mg_c2_attacker_init(w, y);
    mg_c2_attack_run(w, rom, y);
}
CMD(cmd_runic){ w[0x3e4c + y] |= 4; plain(w, rom); mg_c2_attack_self(w, rom, y); }
CMD(cmd_defend){ mg_c2_flag1_set(w, y, 2); plain(w, rom); mg_c2_attack_self(w, rom, y); }
CMD(cmd_row){ w[0x3aa1 + y] ^= 0x20; plain(w, rom); mg_c2_attack_self(w, rom, y); }
/* Imita o golpe especial do monstro desenhado e depois o ataque sorteado. */
CMD(cmd_sketch){
    uint8_t m;
    plain(w, rom);
    w[0xb7] = 0xff;
    w[0x11a9] = 0xaa;
    mg_c2_attack_run(w, rom, y);
    m = w[0x3417];
    if(m & 0x80) return;
    w[0x3417] = y;
    w[0x3c81 + y] = w[0x3c81 + m];
    w[0x322d + y] = w[0x322d + m];
    w[0x3415] = 0;
    w[0xb6] = w[0x3400];
    w[0x3400] = 0xff;
    w[0xb2] |= 1;
    mg_c2_command_attack(w, rom, m);
}
CMD(cmd_control){
    if(w[0x3ef9 + y] & 0x10){ refused(w, y); mg_c2_command_attack(w, rom, w[0x32b8 + y]); return; }
    plain(w, rom);
    w[0x11a9] = 0xa6;
    w[0x11a2] &= 0xfe;
    w[0x11a4] |= 0x20;
    mg_c2_attack_run(w, rom, y);
}
CMD(cmd_leap){ plain(w, rom); w[0x11a9] = 0xa8; w[0x11a2] &= 0xfe; w[0xbb] = 0x40; mg_c2_attack_run(w, rom, y); }
CMD(cmd_rage){
    if(w[0x33a8 + y] == 0xff){                                /* primeiro uso: a furia escolhida no menu */
        uint8_t from = w[0x3a93] < 0x14 ? w[0x3a93] : 0;
        w[0x33a8 + y] = w[0x33a8 + from];
        w[0x33a9 + y] = 0;
    }
    w[0x3a93] = y;
    w[0x3ef9 + y] |= 1;
    mg_c2_rage_set(w, rom, y);
    mg_c2_immunity_fix(w, y);
    mg_c2_command_attack(w, rom, y);
    mg_c2_immunity_update(w, y);
}
/* Danca: em outro cenario ha 1 chance em 2 de tropecar. */
CMD(cmd_dance){
    uint8_t dance;
    w[0x3ef8 + y] |= 1;
    w[0xb7] = 0xff;
    if(w[0x32e1 + y] & 0x80) w[0x32e1 + y] = w[0x3a6f];
    dance = w[0x32e1 + y];
    if(dance != rom[0x2d8e5bu + w[0x11e2]]){
        if(!mg_c2_rand_bit0(w, rom)){
            w[0x3ef8 + y] &= 0xfe;
            w[0x3401] = 6;
            w[0xb5] = 0x20;
            mg_c2_plain_command(w, rom, 0x20);
            mg_c2_attack_self(w, rom, y);
            return;
        }
        w[0xb7] = w[0x11e2] = rom[0x11f9abu + dance];
    }
    cmd_magic(w, rom, y);
}
CMD(cmd_jump){
    unsigned left = 0;
    uint8_t r;
    mg_c2_target_rules(w, rom, w[0xb5], 0);
    if(w[0x3b69 + y]) left = !w[0x3b68 + y] || mg_c2_rand_bit0(w, rom);
    mg_c2_attacker_weapon(w, y, left);
    w[0x11a4] = 0x20;
    w[0xb3] |= 0x20;
    w[0xbd]++;
    mg_c2_jump_weapon(w, w[0x3ca8 + y]);
    mg_c2_jump_weapon(w, w[0x3ca9 + y]);
    if(w[0x3c44 + y] & 0x80){                                 /* de 2 a 4 saltos */
        w[0x3a8e]--;
        r = mg_c2_rand(w, rom);
        w[0x3a70] = (uint8_t)(w[0x3a70] + 1 + (r < 0x40) + (r < 0x10));
    }
    w[0x3ef9 + y] &= 0xdf;
    mg_c2_attack_run(w, rom, y);
}
CMD(cmd_gil){
    mg_c2_target_rules(w, rom, w[0xb5], (uint8_t)(w[0xb5] << 1));
    w[0x11a4] |= 0x20;
    w[0x11a9] = 0xa0;
    mg_c2_attack_run(w, rom, y);
}
CMD(cmd_gp_rain){
    plain(w, rom);
    w[0x11a6]++;
    w[0x11a2] |= 0x60;
    w[0x3414] = 0;
    if(y >= 8) w[0x3412] = 5;
    w[0x11a9] = 0xa2;
    mg_c2_attack_run(w, rom, y);
}
CMD(cmd_shock){ w[0xb5] = 0x0c; mg_c2_cast(w, rom, y, 0); show(w, 6, 0x21); }

/* ---- acoes internas ---- */
CMD(act_animate_21){ (void)rom; (void)y; w[0x3a2a] = 0; show(w, 0x10, w[0xb6]); }
CMD(act_animate_25){ (void)rom; (void)y; w[0x3a2a] = 0; show(w, 2, w[0xb6]); }
CMD(act_animate_23){ (void)rom; (void)y; show(w, 0x0f, w[0xb6]); }
CMD(act_animate_2b){ (void)rom; (void)y; wr16(w + 0x3a2a, rd16(w + 0xb8)); show(w, 0x14, w[0xb6]); }
/* Dano de tempo (veneno, dreno) ou regeneracao, conforme $B6. */
CMD(act_tick){
    unsigned v;
    uint8_t kind = w[0xb6];
    if(!w[0x3a77]) return;
    w[0x3aa1 + y] &= 0xef;
    if(w[0x3aa0 + y] & 0x10) return;
    plain(w, rom);
    w[0xb3] &= 0x6f;
    w[0xb5] = 0x12;
    w[0x11a2] = 0x68;
    w[0x11a4] = (uint8_t)((w[0x11a4] & 0xfe) | (kind >> 1 & 1));
    if(kind & 4){                                             /* o veneno piora a cada vez */
        w[0xbd] = w[0x3e24 + y];
        v = (w[0x3e24 + y] + 2u) & 255u;
        w[0x3e24 + y] = (uint8_t)(v < 0x0f ? v : 0x0e);
        w[0x11a1] = 8;
    }
    w[0xe8] = w[0x3b40 + y];
    v = mg_c2_mul24(w, (uint16_t)rd16(w + 0x3c1c + y)) >> 2;
    w[0x11a6] = (uint8_t)(v < 0xfe ? v + 2 : 0xff);
    mg_c2_attack_self(w, rom, y);
}
/* Tira ou devolve inimigos ($B9) da luta; $B8 diz como. */
CMD(act_monsters){
    int i;
    uint8_t how = w[0xb8];
    (void)rom; (void)y;
    wr16(w + 0x3a2a, 0);
    w[0xb9] &= w[0x3a73];
    for(i = 0x12; i >= 8; i -= 2) if(w[0x3019 + i] & w[0xb9]) mg_c2_monster_switch(w, how, (uint8_t)i);
    show(w, 0x13, w[0xb6]);
}
void mg_c2_monster_switch(uint8_t *w, uint8_t how, uint8_t y){
    uint8_t m = w[0x3019 + y];
    switch(how){
    case 0: wr16(w + 0x3bf4 + y, rd16(w + 0x3c1c + y));       /* volta curado; segue */
    /* fall through */
    case 2:
        clear_bits(w + 0x3a3a, m);
        w[0x2f2f] |= m; w[0x3a2b] |= m; w[0x2f4f] |= m; w[0x3409] |= m;
        w[0x3a95] = 0;
        return;
    case 1: w[0x2f4d] |= m; break;
    case 4: w[0x3a95] = 0xff; break;
    default: break;
    }
    clear_bits(w + 0x3409, m);
    clear_bits(w + 0x2f2f, m);
    w[0x3a2a] |= m;
    w[0x3ef9 + y] |= 0x20;
    if(how == 5) w[0x3ee4 + y] |= 0x80;
}
CMD(act_forced_cast){
    uint8_t x = w[0xb6], attack = w[0xb8];
    (void)y;
    w[0xb6] = attack;
    if(attack == 0x0d){
        w[0x3204 + x] |= 0x10;
        if(!w[0x3a77]) return;
    }
    w[0xb5] = 2;
    mg_c2_target_rules(w, rom, 2, attack);
    mg_c2_attacker_init(w, x);
    w[0xb0] &= 0xef;
    w[0x11a3] = 2;
    w[0x11a4] |= 0x20;
    w[0x11a5] = 0;
    mg_c2_attack_self(w, rom, x);
}
/* Tela de analise: nivel, PV, PM e fraquezas. */
CMD(act_scan){
    uint8_t x = w[0xb6], weak;
    unsigned i;
    (void)rom; (void)y;
    w[0x2d72] = 0xff;
    w[0x2d6e] = 2;
    w[0x2f36] = w[0x2f37] = w[0x2f3a] = 0;
    w[0x2f35] = w[0x3b18 + x];
    w[0x2d6f] = 0x34;
    mg_c2_gfx_call(w, 4);
    wr16(w + 0x2f35, rd16(w + 0x3bf4 + x));
    wr16(w + 0x2f38, rd16(w + 0x3c1c + x));
    w[0x2d6f] = 0x30;
    mg_c2_gfx_call(w, 4);
    wr16(w + 0x2f35, rd16(w + 0x3c08 + x));
    wr16(w + 0x2f38, rd16(w + 0x3c30 + x));
    if(rd16(w + 0x3c30 + x)){ w[0x2d6f] = 0x31; mg_c2_gfx_call(w, 4); }
    w[0x2d6f] = 0x15;
    weak = (uint8_t)(w[0x3be0 + x] & ~(w[0x3be1 + x] | w[0x3bcc + x] | w[0x3bcd + x]));
    w[0xee] = weak;
    for(i = 0; i < 8; i++){
        if(weak >> i & 1) mg_c2_gfx_call(w, 4);
        w[0x2d6f]++;
    }
}
/* Fim do tempo de um estado: $B8 traz quais acabaram. */
CMD(act_status_end){
    uint8_t x = w[0x3a7d], which = w[0xb8];
    (void)y;
    plain(w, rom);
    w[0xb5] = 0x12;
    w[0xb0] &= 0xef;
    w[0xb8] = which >> 4;
    if(which & 1) w[0x11ac] |= 0x10;
    if(which & 2) w[0x11ac] |= 0x80;
    if(which & 4) w[0x11ad] |= 2;
    if((which & 8) && (w[0x3ee5 + x] & 0x80)){ w[0x11ab] |= 0x80; w[0xb5] = 2; w[0xb6] = 0x78; }
    w[0x11a4] |= 4;
    mg_c2_attack_self(w, rom, x);
}
/* Fuga: retira da luta todos os que conseguiram ($3A38). */
CMD(act_escape){
    uint8_t set, last = y;
    int i;
    if(!w[0x2f45]) return;
    wr16(w + 0x3a28, 0x0902);
    if(!(w[0xb1] & 2)){
        if(!w[0x3a38]) return;
        set = w[0x3a38];
        w[0x3a38] = 0;
        mg_c2_gfx_clear(w);
        w[0xb8] = set;
        for(i = 6; i >= 0; i -= 2){
            uint8_t m = w[0x3018 + i];
            if(!(w[0xb8] & m)) continue;
            clear_bits(w + 0xb8, m);
            if(w[0x3219 + i] || (w[0x3aa0 + i] & 0x50) || !(w[0x3aa0 + i] & 1) || (w[0x3ee4 + i] & 2)
               || (w[0x3ef9 + i] & 0x20)) continue;
            w[0xb8] |= m; w[0x3a39] |= m; w[0x2f4c] |= m;
            w[0x3aa1 + i] |= 0x40;
            w[0x3204 + i] |= 0x40;
            mg_c2_links_release(w, rom, (uint8_t)i);
            last = (uint8_t)i;
        }
        if(!w[0xb8]) return;
        w[0xb9] = 0;
        mg_c2_gfx_actors(w, last);
        mg_c2_gfx_store_targets(w);
        wr16(w + 0x3a28, 0x2206);
    }
    mg_c2_gfx_push(w);
}
CMD(act_jump_back){ (void)rom; (void)y; show(w, 0x0e, w[0x3a7d] >> 1); }
CMD(act_seize_drain){
    w[0x3aa1 + y] &= 0xef;
    plain(w, rom);
    w[0x11ae] = 0;
    w[0x11af] = w[0x11a6] = 0x10;
    w[0x11a2] = 0x28;
    w[0x11a3] = 2;
    w[0x11a4] |= 2;
    w[0x3a46] |= 2;
    w[0xb2] &= 0x7f;
    w[0xb5] = 0x12;
    mg_c2_attack_run(w, rom, y);
}
CMD(act_variable_add){                                        /* $B8: bit 7 soma, bit 6 = negativo */
    uint8_t v;
    (void)rom;
    mg_c2_ai_var_get(w, w[0xb6], y);
    if(!(w[0xb8] & 0x80)){ w[0xb8] &= 0x3f; w[0xee] = 0; }
    else w[0xb8] &= 0x7f;
    v = w[0xb8];
    if(v & 0x40) v = (uint8_t)((v ^ 0xbf) + 1);
    w[0xee] = (uint8_t)(w[0xee] + v);
    mg_c2_ai_var_set(w, w[0xb6], y, w[0xee]);
}
CMD(act_variable_bit){
    uint8_t bit = mg_c2_bit_from_index(w[0xb9]), v;
    (void)rom;
    mg_c2_ai_var_get(w, w[0xb8], y);
    v = w[0xee];
    if(--w[0xb6] & 0x80) v ^= bit;
    else if(--w[0xb6] & 0x80) v |= bit;
    else v = (uint8_t)(v & ~bit);
    mg_c2_ai_var_set(w, w[0xb8], y, v);
}
/* Poe ou tira do proprio inimigo o estado numero $B8. */
static void own_status(uint8_t *w, const uint8_t *rom, uint8_t y, int remove){
    uint8_t i, bit;
    plain(w, rom);
    bit = mg_c2_bit_position(w[0xb8], 0, &i);
    w[0x11aa + i] |= bit;
    w[0xb5] = 0x12;
    if(remove) w[0x11a4] |= 4;
    mg_c2_attack_self(w, rom, y);
}
void mg_c2_ai_special(uint8_t *w, const uint8_t *rom, uint8_t what, uint8_t y){   /* tabela C2:1F09 */
    uint8_t slot;
    switch(what){
    case 0x00: wr16(w + 0x3dc0 + y, 0); break;                /* zera o relogio dele */
    case 0x01: mg_c2_ai_targets(w, rom, w[0xb8], y, 1); or16(w + 0x3a3c, rd16(w + 0xb8)); break;   /* invencivel */
    case 0x02: w[0x3a6e] = 8; break;                          /* encerra a luta */
    case 0x03:                                                /* o personagem entra no grupo */
        w[0x1edf] |= 8;
        slot = w[0x3ed9 + y];
        w[0xee] = (uint8_t)(((w[0x1850 + slot] | 0x40) & 0xe0) | w[0x1a6d]);
        w[0x1850 + slot] = (uint8_t)(w[0xee] | y << 2);
        break;
    case 0x04: wr16(w + 0x3a44, 0); break;                    /* zera o relogio da luta */
    case 0x05: mg_c2_ai_targets(w, rom, w[0xb8], y, 1); and16(w + 0x3a3c, ~rd16(w + 0xb8)); break;
    case 0x06: mg_c2_ai_targets(w, rom, w[0xb8], y, 1); w[0x2f46] |= w[0xb9]; break;
    case 0x07: mg_c2_ai_targets(w, rom, w[0xb8], y, 1); clear_bits(w + 0x2f46, w[0xb9]); break;
    case 0x08: if(mg_c2_ai_targets(w, rom, w[0xb8], y, 1)) w[0x3ac9 + y] = 0xff; break;
    case 0x09: w[0x3a6e] = 0x0a; break;
    case 0x0b: own_status(w, rom, y, 0); break;
    case 0x0c: own_status(w, rom, y, 1); break;
    case 0x0d: w[0x3ef9 + y] |= 0x20; break;
    default: break;
    }
}
CMD(act_special){ mg_c2_ai_special(w, rom, w[0xb6], y); }

/* ---- tabela C2:19C7 ---- */
typedef void Command(uint8_t *w, const uint8_t *rom, uint8_t y);
static Command *const COMMAND[0x34] = {
    [0x00] = cmd_fight, [0x01] = cmd_item, [0x02] = cmd_magic, [0x03] = cmd_morph, [0x04] = cmd_revert,
    [0x05] = cmd_steal, [0x06] = cmd_strike, [0x07] = cmd_bushido, [0x08] = cmd_throw, [0x09] = cmd_tools,
    [0x0a] = cmd_blitz, [0x0b] = cmd_runic, [0x0c] = cmd_plain_cast, [0x0d] = cmd_sketch, [0x0e] = cmd_control,
    [0x0f] = cmd_magitek, [0x10] = cmd_rage, [0x11] = cmd_leap, [0x13] = cmd_dance, [0x14] = cmd_row,
    [0x15] = cmd_defend, [0x16] = cmd_jump, [0x17] = cmd_magic, [0x18] = cmd_gp_rain, [0x19] = cmd_esper,
    [0x1a] = cmd_lore_2e, [0x1b] = cmd_lore_02, [0x1c] = cmd_gil, [0x1d] = cmd_plain_cast, [0x1e] = cmd_shock,
    [0x20] = mg_c2_formation_change, [0x21] = act_animate_21, [0x22] = act_tick, [0x23] = act_animate_23,
    [0x24] = act_monsters, [0x25] = act_animate_25, [0x26] = act_forced_cast, [0x27] = act_scan,
    [0x29] = act_status_end, [0x2a] = act_escape, [0x2b] = act_animate_2b, [0x2c] = act_jump_back,
    [0x2d] = act_seize_drain, [0x2e] = act_variable_add, [0x2f] = act_variable_bit, [0x30] = act_special
};
void mg_c2_command(uint8_t *w, const uint8_t *rom, uint8_t command, uint8_t y){
    if(command < 0x34 && COMMAND[command]) COMMAND[command](w, rom, y);
}
