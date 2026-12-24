#!/usr/bin/env python3
"""SDL2 ROM-derived ordinary battle laboratory, using native C99 rules."""
import argparse,json,time,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from PIL import Image,ImageDraw
from demo.first_playable import Demo,SDL,KEYS,W,H,read_rom,pose
from demo.battle_lab import BattleLab,get,PARTY

class Game(Demo):
    def __init__(self,rom):
        super().__init__(rom);self.lab=BattleLab(self.host,rom);self.selected=0
        self.inspect();self.enemy=self.monsters[0][2];self.inspect()
        self.party_sprites=[pose(rom,0,6,2),pose(rom,14,6,0),pose(rom,14,6,0)]
        self.notice='';self.last_return=None;self.targeting=False
    def key(self,key):
        b=self.lab
        if key==98 and b.phase=='field':b.start()
        elif key==13 and b.phase=='victory':
            if b.return_field():self.last_return=(b.e.xp.total_exp,b.e.xp.gil_award)
        elif b.phase=='combat':
            if self.targeting:
                if key==13:
                    self.targeting=False;self.notice='' if b.attack(self.selected) else 'Comando recusado.'
                elif key==8:self.targeting=False
                return
            if key in (49,50,51):self.selected=key-49
            elif key in (1073741906,1073741904):self.selected=(self.selected-1)%3
            elif key in (1073741905,1073741903):self.selected=(self.selected+1)%3
            elif key==13:
                if self.selected in b.ready():self.targeting=True;self.notice=''
                else:self.notice='Selecione um personagem com ATB pronto.'
    def tick_game(self,buttons=()):
        if self.lab.phase=='field':super().tick(buttons)
        else:self.lab.tick()
    def frame(self):
        b=self.lab;w=b.w
        if b.phase=='field':
            im=super().frame();d=ImageDraw.Draw(im);d.rectangle((0,384,W,H),fill='#09101c');d.text((12,390),'MAGITEK R02 | NARSHE - LABORATORIO',fill='#e4d4ac')
            d.text((12,408),f'Terra X:{self.fixed()[0]//4096} Y:{self.fixed()[1]//4096} Gil:{self.lib.magitek_get_gil(self.p)}',fill='white')
            d.text((12,425),'Setas: andar  B: batalha de teste  Esc: sair' if not self.last_return else f'Vitoria: {self.last_return[0]} EXP / {self.last_return[1]} gil | B: novo encontro',fill='#a2c7de');return im
        im=Image.new('RGBA',(W,H),'#101d2d');d=ImageDraw.Draw(im)
        d.rectangle((0,58,511,300),fill='#233c4b');d.rectangle((0,230,511,300),fill='#304554')
        d.text((14,12),'MAGITEK R02 | COMBATE NATIVO - LAB',fill='#e4d4ac');d.text((14,32),'Formacao 000 | monstro ROM ID 025 | cenario de teste',fill='white')
        hp=get(w,0x3bfc)
        if hp or b.phase=='strike':
            enemy=self.enemy.resize((self.enemy.width*3,self.enemy.height*3),Image.Resampling.NEAREST);im.alpha_composite(enemy,(115-enemy.width//2,190-enemy.height//2))
        d.text((45,254),f'ID 025  HP {hp}/27',fill='white');d.text((38,270),'Alvo unico [ID 025]',fill='#e4d4ac')
        if self.targeting:d.rectangle((22,72,205,287),outline='#e4d4ac',width=2)
        for i,(_,_,_,name) in enumerate(PARTY):
            x=350+(20 if i%2 else 0);y=100+61*i
            if b.phase=='strike' and b.actor==i:x-=max(0,6-abs(b.anim-6))*6
            p=self.party_sprites[i];p=p.resize((p.width*3,p.height*3),Image.Resampling.NEAREST);im.alpha_composite(p,(x,y));d.text((x+50,y+10),name,fill='white')
        if b.phase=='strike' and b.last_hit:d.text((92,95),f'-{b.last_hit.damage} HP',fill='#ffda87')
        if b.phase=='aftermath':d.text((40,95),'KO - processando derrota',fill='#ffda87')
        d.rectangle((8,308,503,403),fill='#111a2b',outline='#718fa7',width=2)
        ready=b.ready()
        for i,(_,_,_,name) in enumerate(PARTY):
            x=17+i*162;hp=get(w,0x3bf4+2*i)
            if i==self.selected:d.rectangle((x-3,315,x+149,393),outline='#e4d4ac',width=2)
            d.text((x,322),f'{i+1} {name}   HP {hp}',fill='white');d.text((x,342),'ATB PRONTO' if i in ready else 'ATB aguardando',fill='#a6dec5');d.rectangle((x,362,x+138,369),fill='#344657');gauge=65535 if i in ready else get(w,0x3218+2*i);d.rectangle((x,362,x+int(138*gauge/65535),369),fill='#a6dec5');d.text((x,375),'Fight' if i in ready else 'Aguardando',fill='#e4d4ac' if i in ready else '#93a3b1')
        msg={'intro':'Preparando combate','combat':'1-3 / setas: selecionar ator | Enter: Fight','wait':'Comando em preparacao','strike':'Ataque fisico','aftermath':'Finalizando acao','enemy_strike':'Ataque inimigo','victory':f'VITORIA! {b.e.xp.total_exp} EXP / {b.e.xp.gil_award} gil | Enter: voltar','blocked':b.message}.get(b.phase,b.phase)
        if self.targeting:msg='Alvo ID 025 | Enter: confirmar | Backspace: cancelar'
        d.text((12,412),msg,fill='#e4d4ac');d.text((12,428),self.notice if b.phase=='combat' else 'Esc: sair',fill='#a2c7de');return im

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('rom',type=Path);p.add_argument('--smoke',type=Path);p.add_argument('--record-frames',type=Path);a=p.parse_args();g=Game(read_rom(a.rom));s=SDL(b'Magitek - First Playable R02');n=0
    try:
        def present(buttons=(),capture=False):
            nonlocal n
            g.tick_game(buttons);im=s.draw(g.frame(),bool(a.record_frames or capture));g.lab.presented()
            if a.record_frames:im.save(a.record_frames/f'{n:05}.png')
            n+=1;return im
        if a.smoke:
            a.smoke.mkdir(parents=True,exist_ok=True)
            if a.record_frames:a.record_frames.mkdir(parents=True,exist_ok=True)
            def show(count,name=None,buttons=()):
                for j in range(count):im=present(buttons,bool(name and j==count-1))
                if name:im.save(a.smoke/name)
            start=g.fixed();show(20,'field_start.png');show(32,buttons=('RIGHT',));assert g.fixed()==start;show(32,'field_moved.png',('UP',));moved=g.fixed();assert moved==(start[0],start[1]-8192)
            g.key(98);show(12,'battle_intro.png')
            for _ in range(10000):
                if g.lab.ready() or g.lab.phase=='blocked':break
                present()
            assert g.lab.ready(),g.lab.message
            g.key(49+g.lab.ready()[0]);show(1,'battle_ready.png');g.key(13);show(15,'battle_target.png');g.key(13)
            for _ in range(10000):
                if g.lab.phase in ('victory','blocked'):break
                phase=g.lab.phase;im=present(capture=True)
                if phase=='strike' and g.lab.anim==6:im.save(a.smoke/'battle_hit.png')
                if phase=='aftermath' and g.lab.anim==6:im.save(a.smoke/'battle_ko.png')
            assert g.lab.phase=='victory',g.lab.message;show(60,'victory.png');g.key(13);show(30,'field_return.png');assert g.lab.phase=='field' and g.fixed()==moved
            assert g.lab.e.xp.total_exp==37 and g.lab.e.xp.gil_award==30 and g.lib.magitek_get_gil(g.p)==30
            print(json.dumps(dict(start_fixed=start,moved_fixed=moved,return_fixed=g.fixed(),blocked_right=True,events=g.lab.events,experience=g.lab.e.xp.total_exp,gil=g.lib.magitek_get_gil(g.p),SDL2_frames=n,emulator_runtime=False,imported_state=False),indent=2));return
        held=set();running=True;deadline=time.monotonic()
        while running:
            for kind,key in s.events():
                if kind=='quit' or (kind=='down' and key==27):running=False
                elif kind=='blur':held.clear()
                elif kind=='down':
                    g.key(key)
                    if key in KEYS:held.add(KEYS[key])
                    if key==98:held.clear()
                elif kind=='up' and key in KEYS:held.discard(KEYS[key])
            present(tuple(held));deadline+=1/60;now=time.monotonic();time.sleep(max(0,deadline-now));deadline=max(deadline,now)
    finally:s.close()
if __name__=='__main__':main()
