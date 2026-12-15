#include "magitek.h"
#include <stdio.h>

int main(void) {
    MagitekState st;
    magitek_reset(&st);
    magitek_step(&st, 0, 180);
    magitek_step(&st, BTN_START, 1);
    magitek_field_init(&st, 0x0012, 7, 0);
    magitek_step(&st, BTN_DOWN, 32);
    printf("{\"frame\":%u,\"mode\":%d,\"map_id\":\"0x%04X\",\"x\":%u,\"y\":%u,\"rng\":%u}\n",
           st.frame_count, (int)st.mode, magitek_get_map_id(&st),
           magitek_get_player_x(&st), magitek_get_player_y(&st), magitek_get_rng(&st));
    return 0;
}
