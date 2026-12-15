#pragma once
#include "magitek.h"
#include <array>
#include <cstdint>
class MagitekSession {
    MagitekState state{};
public:
    MagitekSession(){ reset(); }
    void reset(){magitek_reset(&state);}
    bool field(int map,int x,int y){if(map<0||map>1023||x<0||x>255||y<0||y>255)return false; magitek_reset(&state);magitek_field_init(&state,map,x,y);return true;}
    bool step(int mask,int frames){if(mask<0||mask>4095||frames<1||frames>600)return false;magitek_step(&state,mask,frames);return true;}
    bool step_map(int mask,int map_id,const uint8_t* tiles,size_t count,int width,int height,const uint8_t* props,size_t prop_count,const uint8_t* occupied,size_t occupied_count,int z){
        if(mask<0||mask>4095||map_id<0||map_id>1023||width<1||width>128||height<1||height>128||z<0||z>3)return false;
        return magitek_step_map(&state,mask,map_id,tiles,count,width,height,props,prop_count,occupied,occupied_count,z)==0;
    }
    bool load(const uint8_t* data,size_t size,int mode,int64_t frame,int mask){if(!data||size!=MAGITEK_WRAM_SIZE||mode<0||mode>4||frame<0||frame>UINT32_MAX||mask<0||mask>4095)return false;magitek_reset(&state);return magitek_load_wram(&state,data,size)==0&&magitek_set_context(&state,mode,frame,mask)==0;}
    const MagitekState& get() const{return state;}
    int map()const{return magitek_get_map_id(&state);}
    int x()const{return magitek_get_player_x(&state);}
    int y()const{return magitek_get_player_y(&state);}
    int gil()const{return magitek_get_gil(&state);}
    int count(int id)const{return id>=0&&id<255?magitek_inventory_count(&state,id):-1;}
};
