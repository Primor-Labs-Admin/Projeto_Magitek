#!/usr/bin/env python3
"""R01 SDL2 native-core field sandbox. No emulator, no imported state/trace.
Battle inspector reads native formation/monster data; not a battle simulation.
"""
import argparse
import ctypes as C
import ctypes.util
import json
from pathlib import Path
import sys
import time
from PIL import Image, ImageDraw
ROOT=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(ROOT),str(ROOT/'tools')]
from magitek.native_host import MagitekNativeHost
from studio_import import read_rom
from studio_field import region, layer_layout, terrain, pose
from studio_scene import composite

W,H=512,448
MAP=39
KEYS={1073741906:'UP',1073741905:'DOWN',1073741904:'LEFT',1073741903:'RIGHT'}

class SDL:
    def __init__(self,title=b'Magitek - First Playable R01'):
        name=C.util.find_library('SDL2-2.0') or 'libSDL2-2.0.so.0'
        self.lib=C.CDLL(name)
        p=C.c_void_p;i=C.c_int;u=C.c_uint32
        for name,args,rest in [
            ('SDL_Init',[u],i),('SDL_GetError',[],C.c_char_p),('SDL_Quit',[],None),
            ('SDL_CreateWindow',[C.c_char_p,i,i,i,i,u],p),('SDL_DestroyWindow',[p],None),
            ('SDL_CreateRenderer',[p,i,u],p),('SDL_DestroyRenderer',[p],None),
            ('SDL_CreateTexture',[p,u,i,i,i],p),('SDL_DestroyTexture',[p],None),
            ('SDL_UpdateTexture',[p,p,p,i],i),('SDL_RenderCopy',[p,p,p,p],i),
            ('SDL_RenderPresent',[p],None),('SDL_RenderReadPixels',[p,p,u,p,i],i),
            ('SDL_PollEvent',[p],i)]:
            f=getattr(self.lib,name);f.argtypes=args;f.restype=rest
        self.window=self.renderer=self.texture=None
        self.check(self.lib.SDL_Init(0x20))
        try:
            self.window=self.ptr(self.lib.SDL_CreateWindow(title,0x2fff0000,0x2fff0000,W,H,4))
            self.renderer=self.ptr(self.lib.SDL_CreateRenderer(self.window,-1,1))
            # ABGR8888 = byte RGBA on little-endian Linux.
            self.fmt=0x16762004 if sys.byteorder=='little' else 0x16462004
            self.texture=self.ptr(self.lib.SDL_CreateTexture(self.renderer,self.fmt,1,W,H))
        except Exception:
            self.close();raise
    def error(self): return self.lib.SDL_GetError().decode(errors='replace')
    def check(self,rc):
        if rc<0:raise RuntimeError(self.error())
    def ptr(self,v):
        if not v:raise RuntimeError(self.error())
        return v
    def events(self):
        event=C.create_string_buffer(56)
        while self.lib.SDL_PollEvent(event):
            kind=int.from_bytes(event.raw[:4],sys.byteorder)
            if kind==0x100:yield ('quit',0)
            elif kind in (0x300,0x301):
                key=int.from_bytes(event.raw[20:24],sys.byteorder,signed=True)
                if kind==0x300 and event.raw[13]:continue
                yield ('down' if kind==0x300 else 'up',key)
            elif kind==0x200 and event.raw[12]==13:yield ('blur',0)
    def draw(self,im,capture=False):
        raw=im.tobytes();self.check(self.lib.SDL_UpdateTexture(self.texture,None,raw,W*4));self.check(self.lib.SDL_RenderCopy(self.renderer,self.texture,None,None))
        result=None
        if capture:
            b=C.create_string_buffer(W*H*4);self.check(self.lib.SDL_RenderReadPixels(self.renderer,None,self.fmt,b,W*4));result=Image.frombytes('RGBA',(W,H),b.raw)
        self.lib.SDL_RenderPresent(self.renderer)
        return result
    def close(self):
        if self.texture:self.lib.SDL_DestroyTexture(self.texture)
        if self.renderer:self.lib.SDL_DestroyRenderer(self.renderer)
        if self.window:self.lib.SDL_DestroyWindow(self.window)
        self.lib.SDL_Quit()

class Demo:
    def __init__(self,rom):
        self.rom=rom;self.host=MagitekNativeHost();self.state=self.host.state;self.lib=self.host.lib;self.p=C.byref(self.state)
        prop=region(rom,0x2d8f00+MAP*33,33)
        self.tiles,self.width,self.height,_=layer_layout(rom,prop,0)
        self.terrain=terrain(rom,prop[4]);self.scene,_,errors=composite(rom,prop,0)
        if any(e!='BG3: empty layout' for e in errors):raise ValueError('; '.join(errors))
        self.lib.magitek_field_init(self.p,MAP,30,37)
        self.sprites={};self.formation=None;self.monsters=[]
        self.lib.magitek_battle_formation.argtypes=[C.c_char_p,C.c_size_t,C.c_uint,C.c_void_p,C.c_size_t];self.lib.magitek_battle_formation.restype=C.c_int
        self.lib.magitek_battle_slot.argtypes=[C.c_void_p,C.c_size_t,C.c_uint,C.POINTER(C.c_uint16),C.POINTER(C.c_uint8)];self.lib.magitek_battle_slot.restype=C.c_int
        self.lib.magitek_battle_monster.argtypes=[C.c_char_p,C.c_size_t,C.c_uint,C.c_void_p,C.c_size_t];self.lib.magitek_battle_monster.restype=C.c_int
        self.lib.magitek_render_monster.argtypes=[C.c_char_p,C.c_size_t,C.c_uint,C.c_uint,C.c_void_p,C.c_size_t];self.lib.magitek_render_monster.restype=C.c_int
    def tick(self,buttons):
        if self.formation is None:self.host.step_map(buttons,MAP,self.tiles,self.width,self.height,self.terrain,z=0,timed=False)
    def fixed(self):
        w=self.state.wram;return tuple(int.from_bytes(bytes(w[a:a+3]),'little') for a in (0x869,0x86c))
    def inspect(self):
        if self.formation is not None:self.formation=None;self.monsters=[];return
        # Explicit lab encounter, not an original event or combat initialization.
        f=(C.c_uint8*16)();formation=0
        if self.lib.magitek_battle_formation(self.rom,len(self.rom),formation,f,16):raise RuntimeError('formation read failed')
        monsters=[]
        for slot in range(6):
            ident=C.c_uint16();present=C.c_uint8()
            if self.lib.magitek_battle_slot(f,16,slot,C.byref(ident),C.byref(present)):raise RuntimeError('slot read failed')
            if not present.value:continue
            r=(C.c_uint8*32)();pixels=(C.c_uint8*(128*128*4))()
            if self.lib.magitek_battle_monster(self.rom,len(self.rom),ident.value,r,32):raise RuntimeError('monster read failed')
            if self.lib.magitek_render_monster(self.rom,len(self.rom),ident.value,0,pixels,len(pixels))!=1:raise RuntimeError('monster render failed')
            im=Image.frombytes('RGBA',(128,128),bytes(pixels));bbox=im.getbbox()
            monsters.append((ident.value,int.from_bytes(bytes(r[8:10]),'little'),im.crop(bbox) if bbox else im))
        self.formation=formation;self.monsters=monsters
    def frame(self):
        img=Image.new('RGBA',(W,H),(9,16,28,255));d=ImageDraw.Draw(img)
        if self.formation is None:
            x,y=(v//256 for v in self.fixed());cx=max(0,min(self.scene.width-256,x-128));cy=max(0,min(self.scene.height-192,y-96))
            view=self.scene.crop((cx,cy,cx+256,cy+192));face=self.state.wram[0x87f]&3
            # Original sprite pose indices; field presentation does not yet implement walking animation or PPU priority.
            pos=(4,70,1,6)[face]
            if pos not in self.sprites:self.sprites[pos]=pose(self.rom,0,pos,2)
            view.alpha_composite(self.sprites[pos],(x-cx,y-cy-16));img.alpha_composite(view.resize((512,384),Image.Resampling.NEAREST))
            d=ImageDraw.Draw(img);d.text((12,393),'MAGITEK R01  |  NARSHE / MAP 0x27',fill='#e4d4ac');d.text((12,409),f'Terra  X:{x//16:02} Y:{y//16:02}  Frame:{self.state.frame_count}',fill='white');d.text((12,425),'Setas: andar   B: formacao   Esc: sair',fill='#a2c7de')
        else:
            d.text((16,16),'MAGITEK R01 / INSPECAO DE COMBATE',fill='#e4d4ac');d.text((16,38),f'Formacao ROM {self.formation:03d}  |  sprites e HP nativos',fill='white')
            for i,(ident,hp,im) in enumerate(self.monsters):
                x=24+(i%3)*164;y=90+(i//3)*140;im=im.resize((im.width*2,im.height*2),Image.Resampling.NEAREST);img.alpha_composite(im,(x,y));d.text((x,y+im.height+8),f'ID {ident}   HP {hp}',fill='white')
            d.rectangle((10,362,502,438),outline='#738fa7',width=2);d.text((20,374),'Combate bloqueado: inicializacao e graficos incompletos.',fill='white');d.text((20,393),'Nao simula ataque, vitoria ou recompensas.',fill='#e4d4ac');d.text((20,414),'B: voltar ao campo sem alterar o estado',fill='#a2c7de')
        return img


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('rom',type=Path);p.add_argument('--smoke',type=Path,help='private evidence: SDL readbacks and native state checks');p.add_argument('--record-frames',type=Path,help='optional private SDL readback sequence for smoke');a=p.parse_args();game=Demo(read_rom(a.rom));sdl=SDL()
    try:
        if a.smoke:
            a.smoke.mkdir(parents=True,exist_ok=True)
            if a.record_frames:a.record_frames.mkdir(parents=True,exist_ok=True)
            frame=0
            def present(count=1, name=None, buttons=()):
                nonlocal frame
                for j in range(count):
                    if buttons:game.tick(buttons)
                    im=sdl.draw(game.frame(),bool(a.record_frames or name))
                    if a.record_frames:im.save(a.record_frames/f'{frame:04}.png')
                    if name and j==count-1:im.save(a.smoke/name)
                    frame+=1
            start=game.fixed();present(30,'field_start.png')
            present(32,buttons=('RIGHT',));assert game.fixed()==start
            present(32, 'field_moved.png', ('UP',));moved=game.fixed();assert moved==(start[0],start[1]-8192)
            after=bytes(game.state);game.inspect();assert game.monsters and bytes(game.state)==after
            present(45,'battle_inspector.png');game.inspect();assert bytes(game.state)==after
            present(41,'field_return.png');assert game.formation is None
            print(json.dumps({'start_fixed':start,'moved_fixed':moved,'blocked_right':True,'field_frames':game.state.frame_count,'native_formation_preview':True,'preview_return_state_equal':True,'battle_execution':False,'SDL2_readbacks':frame if a.record_frames else 148}));return
        held=set();running=True;deadline=time.monotonic()
        while running:
            for kind,key in sdl.events():
                if kind=='quit' or (kind=='down' and key==27):running=False
                elif kind=='blur':held.clear()
                elif kind=='down' and key==98:game.inspect();held.clear()
                elif key in KEYS:
                    if kind=='down':held.add(KEYS[key])
                    elif kind=='up':held.discard(KEYS[key])
            game.tick(tuple(held));sdl.draw(game.frame());deadline+=1/60;now=time.monotonic();time.sleep(max(0,deadline-now));deadline=max(deadline,now)
    finally:sdl.close()
if __name__=='__main__':main()
