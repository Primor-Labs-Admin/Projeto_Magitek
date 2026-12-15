#include "session.hpp"
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
using namespace godot;
class MagitekBridge : public RefCounted {
 GDCLASS(MagitekBridge, RefCounted)
 MagitekSession session;
protected:
 static void _bind_methods(){
 ClassDB::bind_method(D_METHOD("step_map","mask","map_id","tiles","width","height","properties","occupancy","z"), &MagitekBridge::step_map);
 ClassDB::bind_method(D_METHOD("probe_map_move","tiles","width","height","properties","x","y","z","occupied","direction"), &MagitekBridge::probe_map_move);
 ClassDB::bind_method(D_METHOD("read_memory","offset","length"), &MagitekBridge::read_memory);
 ClassDB::bind_method(D_METHOD("character","slot"), &MagitekBridge::character);
 ClassDB::bind_method(D_METHOD("damage_preview","damage","random","defense"), &MagitekBridge::damage_preview);
 ClassDB::bind_method(D_METHOD("reset"), &MagitekBridge::reset);
 ClassDB::bind_method(D_METHOD("init_field","map","x","y"), &MagitekBridge::init_field);
 ClassDB::bind_method(D_METHOD("step","mask","frames"), &MagitekBridge::step);
 ClassDB::bind_method(D_METHOD("snapshot"), &MagitekBridge::snapshot);
 ClassDB::bind_method(D_METHOD("load_wram","bytes","mode","frame","mask"), &MagitekBridge::load_wram);
 ClassDB::bind_method(D_METHOD("inventory_count","id"), &MagitekBridge::inventory_count);
 }
public:
 bool step_map(int mask,int map_id,const PackedByteArray& tiles,int width,int height,const PackedByteArray& props,const PackedByteArray& occupancy,int z){
 return session.step_map(mask,map_id,tiles.ptr(),tiles.size(),width,height,props.ptr(),props.size(),occupancy.is_empty()?nullptr:occupancy.ptr(),occupancy.size(),z);
 }
 int probe_map_move(const PackedByteArray& tiles,int width,int height,const PackedByteArray& props,int x,int y,int z,bool occupied,int direction) const {
 if(width<1||height<1||width>128||height>128||x<0||y<0||z<0||z>3||direction<1||direction>4)return -1;
 return magitek_probe_map_move(tiles.ptr(),tiles.size(),width,height,props.ptr(),props.size(),x,y,z,occupied?1:0,direction);
 }
 PackedByteArray read_memory(int offset,int length)const{PackedByteArray b;if(offset<0||length<0||length>4096||offset>int(MAGITEK_WRAM_SIZE)-length)return b;b.resize(length);for(int i=0;i<length;i++)b.set(i,session.get().wram[offset+i]);return b;}
 PackedByteArray character(int slot)const{PackedByteArray b;uint8_t raw[37];if(slot<0||magitek_get_character(&session.get(),unsigned(slot),raw,37)!=0)return b;b.resize(37);for(int i=0;i<37;i++)b.set(i,raw[i]);return b;}
 int damage_preview(int damage,int random,int defense)const{if(damage<0||damage>65535||random<0||random>255||defense<0||defense>255)return -1;return magitek_damage_defense(magitek_damage_variance(damage,random),defense);}
 void reset(){session.reset();}
 bool init_field(int map,int x,int y){return session.field(map,x,y);}
 bool step(int mask,int frames){return session.step(mask,frames);}
 bool load_wram(const PackedByteArray& bytes,int mode,int64_t frame,int mask){return session.load(bytes.ptr(),bytes.size(),mode,frame,mask);}
 int inventory_count(int id)const{return session.count(id);}
 Dictionary snapshot()const{Dictionary d;auto &s=session.get();d["frame"]=int64_t(s.frame_count);d["mode"]=int(s.mode);d["map"]=session.map();d["x"]=session.x();d["y"]=session.y();d["gil"]=session.gil();return d;}
};
void init(ModuleInitializationLevel level){if(level==MODULE_INITIALIZATION_LEVEL_SCENE)ClassDB::register_class<MagitekBridge>();}
void uninit(ModuleInitializationLevel){}
extern "C" GDExtensionBool GDE_EXPORT magitek_library_init(GDExtensionInterfaceGetProcAddress addr,GDExtensionClassLibraryPtr lib,GDExtensionInitialization* initialization){GDExtensionBinding::InitObject obj(addr,lib,initialization);obj.register_initializer(init);obj.register_terminator(uninit);obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);return obj.init();}
