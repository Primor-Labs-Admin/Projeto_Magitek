/* Liga os modulos: cada chamada que o campo e o mapa-mundi fazem para fora,
 * pelo endereco original, cai na versao em C. */
#include "magitek_c0.h"
#include "magitek_c1.h"
#include "magitek_c2.h"
#include "magitek_c3.h"
#include "magitek_7e.h"
#include "magitek_e5.h"
#include "magitek_ee.h"
#include "magitek_game.h"
#include "magitek_hw.h"

static const uint8_t *the_rom;

static void battle_screen(void *user, uint8_t *w, uint8_t what){ (void)user; mg_c1_ask_from_rules(w, the_rom, what); }
void mg_game_battle(uint8_t *w, const uint8_t *rom){
    mg_c2_battle_start(w, rom);
    for(;;){
        if(mg_c2_loop_before_end(w, rom)) continue;
        switch(mg_c2_battle_end(w, rom)){
        case MG_C2_END_NO: mg_c2_loop_after_end(w, rom); break;
        case MG_C2_END_NEXT: mg_c2_battle_setup(w, rom); break;
        case MG_C2_END_OVER: return;
        default: break;                                                    /* uma cena entrou na fila: a luta segue */
        }
    }
}
static void module(void *user, uint8_t *w, uint32_t entry){
    const uint8_t *rom = the_rom;
    (void)user;
    switch(entry){
    case 0xc20000: mg_game_battle(w, rom); break;
    case 0xc26800: mg_c2_screen_credits(w, rom); break;
    case 0xc26803: mg_c2_screen_title(w, rom); break;
    case 0xc26806: mg_c2_screen_island(w, rom); break;
    case 0xc26809: mg_c2_screen_ruin(w, rom); break;
    case 0xc30000: mg_c3_menu(w, rom); break;
    case 0xc30012: mg_c3_ending(w, rom); break;
    case 0xc30018: mg_c3_scenery_opening(w, rom); break;
    case 0xe5f400: mg_e5_the_end(w, rom); break;
    case 0xee0000: mg_ee_world(w, rom); break;
    case 0xee0012: mg_ee_trench(w, rom); break;
    case 0xee0015: mg_ee_opening(w, rom); break;
    }
}
void mg_game_link(const uint8_t *rom){
    the_rom = rom;
    mg_c2_gfx_set_hook(battle_screen, 0);
    mg_c0_set_module_hook(module, 0);
}
void mg_game(uint8_t *w, const uint8_t *rom){ mg_game_link(rom); mg_c0_game(w, rom); }
void mg_game_resume(uint8_t *w, const uint8_t *rom, unsigned place){
    mg_game_link(rom);
    mg_hw_rest(MG_HW_REST_NONE);
    if(place == MG_HW_REST_FIELD) mg_c0_field_resume(w, rom); else mg_c0_world_resume(w, rom);
    mg_c0_game(w, rom);
}
