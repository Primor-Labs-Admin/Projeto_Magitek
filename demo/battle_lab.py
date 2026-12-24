"""ROM-derived normal encounter laboratory. No savestate or emulator runtime.
The laboratory chooses a normal formation and unmounted party; not the opening event.
Only native supported combat paths are permitted; unsupported transitions stop.
"""
import ctypes as C
from magitek.native_host import MagitekStateStruct

class Return(C.Structure):
    _fields_=[('field',MagitekStateStruct),('phase',C.c_uint32),('formation',C.c_uint16)]
class Rewards(C.Structure):
    _fields_=[(k,C.c_uint32) for k in ('total_exp','exp_per_survivor','gil_award','gil_before','gil_after')]+[(k,C.c_uint32*4) for k in ('exp_before','exp_award','exp_after')]+[(k,C.c_uint8) for k in ('survivors','cat_hood','applied')]
class Victory(C.Structure):
    _fields_=[('applied',C.c_uint8),('magic_points',C.c_uint8),('levels',C.c_uint8*4),('drops',C.c_uint8*6),('quantities',C.c_uint8*6),('count',C.c_uint8)]
class Encounter(C.Structure):
    _fields_=[('suspended',Return),('xp',Rewards),('victory',Victory),('phase',C.c_uint32),('map',C.c_uint16),('width',C.c_uint),('height',C.c_uint),('tiles',C.c_uint8*16384),('terrain',C.c_uint8*512)]
class Hit(C.Structure):
    _fields_=[(k,C.c_uint16) for k in ('targets','base_damage','damage','hp_before','hp_after')]+[(k,C.c_uint8) for k in ('actor','attack','hit_rate','hit_roll','critical_roll','variance_roll','rng_calls')]

PARTY=((0,0,3,'Terra'),(15,33,1,'Biggs'),(14,32,1,'Wedge'))
def get(w,a,n=2):return int.from_bytes(bytes(w[a:a+n]),'little')
def put(w,a,v,n=2):w[a:a+n]=int(v).to_bytes(n,'little')

def init_party(w,rom):
    # EventCmd_40, InitMaxHP/MP, UpdateExp, UpdateTerra (S3575:1030-1344).
    # Explicit lab levels, not a claim of replaying the original event.
    for order,(slot,actor,level,name) in enumerate(PARTY):
        p=rom[0x2d7ca0+22*actor:0x2d7ca0+22*(actor+1)];a=0x1600+37*slot
        w[a:a+37]=bytes(37);w[a]=actor;w[a+1]=0 if actor==0 else 14
        w[a+2:a+8]=bytes([ord(ch)-65+128 if ch.isupper() else ord(ch)-97+154 for ch in name])+bytes([255])*(6-len(name))
        w[a+8]=level
        hp=p[0]+sum(rom[0x26f4a0:0x26f4a0+level-1]);mp=p[1]+sum(rom[0x26f502:0x26f502+level-1])
        for off,v in ((9,hp),(11,hp),(13,mp),(15,mp)):put(w,a+off,v)
        put(w,a+17,8*sum(get(rom,0x2d8220+2*i) for i in range(level-1)),3)
        w[a+22:a+30]=p[2:10];w[a+30]=255;w[a+31:a+37]=p[15:21]
        flags=0x41|(order<<3)|(0x80 if order==0 else 0)
        w[0x1850+slot]=flags;w[0x867+0x29*slot]=flags
        if actor==0:
            for k in range(16):
                spell,lv=rom[0x2ce3c0+2*k:0x2ce3c2+2*k]
                if spell<54 and lv<=level:w[0x1a6e+spell]=255
    w[0x1a6d]=1

class BattleLab:
    def __init__(self,host,rom):
        self.host=host;self.s=host.state;self.w=self.s.wram;self.rom=rom;self.p=C.byref(self.s);self.lib=host.lib
        self.e=Encounter();self.hit=Hit();self.detail=C.c_int();self.phase='field';self.message='';self.last_hit=None;self.actor=None;self.anim=0;self.events=[];self.target=0;self.field_before=None
        P=C.POINTER(MagitekStateStruct);R=[P,C.c_char_p,C.c_size_t]
        signatures={'magitek_battle_suspend_field':([P,C.POINTER(Return)],C.c_int),'magitek_encounter_frame':([P,C.POINTER(Encounter),C.c_char_p,C.c_size_t,C.c_uint16,C.c_uint,C.POINTER(Hit),C.POINTER(C.c_int)],C.c_int),'magitek_battle_init_gauges_normal':(R,C.c_int),'magitek_battle_init_atb_rates':([P],C.c_int),'magitek_battle_update_dead':([P],C.c_int),'magitek_battle_random':(R+[C.c_uint],C.c_int),'magitek_battle_player_submit':([P,C.c_uint,C.c_uint8,C.c_uint8,C.c_uint16],C.c_int),'magitek_battle_player_wait_tick':([P,C.c_uint],C.c_int),'magitek_battle_check_end':([P],C.c_int)}
        for name,(args,rest) in signatures.items():f=getattr(self.lib,name);f.argtypes=args;f.restype=rest
        init_party(self.w,rom)
    def log(self,event,**details):self.events.append(dict(event=event,frame=int(self.s.frame_count),**details))
    def signal(self,n=0):return self.lib.magitek_encounter_frame(self.p,C.byref(self.e),self.rom,len(self.rom),0,n,C.byref(self.hit),C.byref(self.detail))
    def stop(self,message):self.message=message;self.phase='blocked';self.log('blocked',reason=message)
    def start(self):
        if self.phase!='field':return False
        # Lab request, not a scripted campaign encounter. Only formation 0.
        before=bytes(self.s);self.field_before=before;self.e=Encounter();self.last_hit=None
        self.w[0x56]=1;put(self.w,0x11e0,0)
        if self.lib.magitek_battle_suspend_field(self.p,C.byref(self.e.suspended))!=1:
            C.memmove(self.p,before,len(before));self.stop('Suspensao nativa recusada');return False
        self.e.phase=1
        if self.signal(12)!=1:
            C.memmove(self.p,before,len(before));self.stop('InitOrdinary recusado');return False
        # S3833: InitBattle RNG per actor, InitGauge; S3825: CheckPlayerAction.
        # Only a normal, status-free, front-row, no-relic-action encounter.
        # Initialization of presentation-dependent flags is a lab boundary,
        # not a claim of a complete original InitBattle.
        w=self.w;w[0x201f]=0;w[0x2f43]=255;put(w,0x3408,0xffff)
        w[0x2f2f]=w[0x3a73];w[0x2f30:0x2f34]=bytes(4) # S4192:705-736: no pending equipment changes
        for i in range(9,-1,-1):
            x=2*i;w[0x3af0+x]=self.lib.magitek_battle_random(self.p,self.rom,len(self.rom),256)
            if not w[0x3aa0+x]&1:continue
            w[0x3204+x]=0;w[0x32e0+x]=0x7f
            if i<4:w[0x3aa0+x]|=2
            else:
                mid=get(w,0x2001+2*(i-4));p=self.rom[0xf0000+32*mid:0xf0000+32*(mid+1)]
                if p[3] or p[4] or p[27] or p[28] or p[29]:self.stop('Estado inicial de monstro fora do escopo');return False
                w[0x3b54+x]=w[0x3b55+x]=255
                w[0x3b40+x]=16+min(23,get(w,0x3c1c+x)//512)
                w[0x3b2c+x]=56+(self.lib.magitek_battle_random(self.p,self.rom,len(self.rom),256)&7)
        if self.lib.magitek_battle_init_gauges_normal(self.p,self.rom,len(self.rom))!=1 or self.lib.magitek_battle_init_atb_rates(self.p)!=1 or self.lib.magitek_battle_update_dead(self.p)!=1:
            self.stop('ATB / UpdateDead recusado');return False
        self.phase='intro';self.anim=0;self.log('initialized',party=[int(w[0x3ed8+2*i]) for i in range(3)],hp=[get(w,0x3bf4+2*i) for i in range(3)],monster_hp=get(w,0x3bfc));return True
    def presented(self):
        # Called only after SDL presents a frame. These are basic frontend animations.
        if self.phase=='intro':
            self.anim+=1
            if self.anim>=12:
                if self.signal(1)!=2:self.stop('InitReady recusado');return
                self.phase='combat';self.log('intro_rendered')
        elif self.phase=='strike':
            self.anim+=1
            if self.anim>=12:
                if self.signal(10)!=3:self.stop('AfterAction1 recusado');return
                self.phase='aftermath';self.anim=0
        elif self.phase=='aftermath':
            self.anim+=1
            if self.anim>=12:
                if self.signal(11) not in (2,3):self.stop('AfterAction2 recusado');return
                if self.lib.magitek_battle_check_end(self.p)==1:
                    if self.signal(2)!=4:self.stop('Recompensas recusadas');return
                    self.phase='victory';self.log('victory',xp=self.e.xp.total_exp,gil=self.e.xp.gil_award);self.anim=0
                else:self.phase='combat'
        elif self.phase=='enemy_strike':
            self.anim+=1
            if self.anim>=12:
                if self.signal(5) not in (2,3):self.stop('Finalizacao do monstro recusada');return
                self.phase='combat'
    def ready(self):return [i for i in range(3) if self.w[0x3aa0+2*i]==0x8f]
    def attack(self,actor):
        if self.phase!='combat' or actor not in self.ready():return False
        if self.lib.magitek_battle_player_submit(self.p,actor,0,255,0x100)!=1:self.stop('Comando Fight recusado');return False
        if self.signal(7)!=3:self.stop('Preparacao Fight recusada');return False
        self.phase='wait';self.actor=actor;self.log('fight_submitted',actor=actor);return True
    def tick(self):
        if self.phase=='combat':
            if self.ready():return # explicit menu wait: no autonomous actions while choosing
            rc=self.signal()
            if rc==3:
                if self.detail.value==8:
                    self.last_hit=Hit.from_buffer_copy(self.hit);self.phase='enemy_strike';self.anim=0;self.log('enemy_hit',damage=self.hit.damage)
                else:self.stop(f'Clock/IA fora do escopo ({self.detail.value})')
            elif rc!=2:self.stop(f'Clock recusado ({rc})')
        elif self.phase=='wait':
            rc=self.lib.magitek_battle_player_wait_tick(self.p,self.actor)
            if rc<0:self.stop('Advance wait recusado');return
            if rc==1:
                if self.signal(9)!=3:self.stop('Fight fora do escopo (RNG/estado/efeito)');return
                self.last_hit=Hit.from_buffer_copy(self.hit);self.log('player_hit',actor=self.hit.actor,damage=self.hit.damage,hp_before=self.hit.hp_before,hp_after=self.hit.hp_after);self.phase='strike';self.anim=0
    def return_field(self):
        if self.phase!='victory':return False
        for _ in range(256):
            rc=self.signal()
            if rc==5:self.phase='field';self.log('returned',gil=int(self.lib.magitek_get_gil(self.p)));return True
            if rc!=4:break
        self.stop('TerminateBattle recusado');return False
