#include "magitek_victory.h"
#include <string.h>
#include "magitek_assets.h"
#include "magitek_shared.h"
static unsigned rd(const uint8_t *p){return p[0]+256u*p[1];}
static unsigned rd24(const uint8_t *p){return rd(p)+65536u*p[2];}
static void wr(uint8_t *p,unsigned v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static unsigned min(unsigned a,unsigned b){return a<b?a:b;}
int magitek_victory_tables(const uint8_t *data,size_t size,MagitekVictoryTables *out){
 if(!data||!out)return -1;
 MagitekVictoryTables t;
 struct {unsigned type,offset;size_t length;uint8_t *dest;} views[]={
  {36,0x2d8220,sizeof t.exp,t.exp},{37,0x26f4a0,sizeof t.hp,t.hp},
  {38,0x26f502,sizeof t.mp,t.mp},{39,0x1fb400,sizeof t.magic_points,t.magic_points},
  {40,0xf3000,sizeof t.drops,t.drops},{9,0xfd00,sizeof t.rng,t.rng},
  {5,0x185000,sizeof t.items,t.items},{41,0x186e00,sizeof t.espers,t.espers},
  {42,0x2ce3c0,sizeof t.natural,t.natural},{43,0x26f490,sizeof t.skills,t.skills}};
 size_t count=sizeof views/sizeof views[0];
 if(size>=4&&!memcmp(data,"MGAS",4)){
  MagitekAssetSection sections[10];for(size_t i=0;i<count;i++)sections[i]=(MagitekAssetSection){views[i].type,0,views[i].length,NULL};
  if(!magitek_asset_get_many(data,size,sections,count))return -1;
  for(size_t i=0;i<count;i++)memcpy(views[i].dest,sections[i].data,views[i].length);
 }else{
  size_t off;if(magitek_rom_verify(data,size,&off)!=1)return -1;
  for(size_t i=0;i<count;i++)memcpy(views[i].dest,data+off+views[i].offset,views[i].length);
 }
 *out=t;return 1;
}
/* C2:604B: low product byte, saturation marker; finalized after level-ups. */
static int learn(uint8_t *list,unsigned spell,unsigned rate,unsigned points){
 if(!rate)return 0;
 if(spell>=54)return -1;
 if(list[spell]!=255){unsigned n=list[spell]+(uint8_t)(rate*points);list[spell]=(uint8_t)(n>=100?128:n);}
 return 0;
}
/* C2:606D-6221: cumulative threshold and ordinary growth/esper bonuses. */
static int levels(uint8_t *w,unsigned p,const MagitekVictoryTables *t,uint8_t *count){
 uint8_t *c=w+0x1600+p;unsigned id=c[0],lv=c[8],esp=c[30];
 if(!lv||lv>99||rd24(c+17)>15000000u||(esp<128&&esp>=27))return -1;
 uint8_t *list=id<12?w+0x1a6e + 54*id:NULL;
 unsigned threshold=0;for(unsigned i=0;i<lv&&i<98;i++)threshold+=8*rd(t->exp+2*i);
 while(lv<99&&rd24(c+17)>=threshold){
  unsigned hp=t->hp[lv-1],mp=t->mp[lv-1];
  if(esp<128){unsigned b=t->espers[11*esp+10];
   if(b<6){unsigned *v=b<3?&hp:&mp;unsigned f=(unsigned[]){26,78,128}[b%3];unsigned add=(*v*f)>>8;*v+=add?add:1;}
   else if(b==6)hp*=2;
   else if(b>=9&&b<=16){unsigned off=26+(b-9)/2;c[off]=(uint8_t)min(128,c[off]+1+(b%2==0));}
   else if(b<128&&b!=7&&b!=8)return -1;
  }
  unsigned h=rd(c+11),m=rd(c+15);
  wr(c+11,(h&0xc000)|min(9999,(h&0x3fff)+hp));wr(c+15,(m&0xc000)|min(999,(m&0x3fff)+mp));
  c[8]=(uint8_t)++lv;(*count)++;
  if((id==0||id==6)&&list){unsigned off=id==0?0:32;for(unsigned i=off;i<off+32;i+=2)if(t->natural[i+1]==lv){unsigned sp=t->natural[i];if(sp>=54)return -1;if(list[sp]!=255)list[sp]=128;}}
  if(id==2||id==5){unsigned off=id==2?0:8,addr=id==2?0x1cf7:0x1d28;for(unsigned i=0;i<8;i++)if(t->skills[off+i]==lv)w[addr]|=(uint8_t)(1u<<i);}
  if(lv<99)threshold+=8*rd(t->exp+2*(lv-1));
 }
 return 0;
}
/* UpdateSRAM in the original copies live data to the WRAM save mirror.
 * Never overwrite the separate battery-backed SRAM array or map with a guess. */
static int sync_party(uint8_t *w){
 unsigned used=0;if(w[0x3a88])return -1;
 for(unsigned i=0;i<4;i++){
  unsigned x=2*i,id=w[0x3ed8+x];if(id&128)continue;
  unsigned p=rd(w+0x3010+x);if(p>=16*37||p%37||(used&(1u<<(p/37)))||id>=16||w[0x1600+p]!=id)return -1;
  used|=1u<<(p/37);uint8_t *c=w+0x1600+p;
  c[20]=w[0x3ee4+x];c[21]=w[0x3ef9+x]&0xc0;
  wr(c+9,rd(w+0x3bf4+x));if(rd(w+0x3c30+x))wr(c+13,rd(w+0x3c08+x));
 }
 for(unsigned i=0;i<256;i++){
  unsigned p=0x2686+5*i,id=w[p],q=w[p+3];
  if(id!=255&&(!q||q>99))return -1;
  w[0x1869+i]=(uint8_t)id;w[0x1969+i]=(uint8_t)(id==255?0:q);
 }
 return 0;
}
int magitek_battle_finish_victory(MagitekState *s,const MagitekVictoryTables *t,const MagitekWinRewards *xp,MagitekVictoryReceipt *receipt){
 if(!s||!t||!xp||!receipt||s->mode!=MG_MODE_BATTLE)return -1;
 if(receipt->applied)return 0;
 if(!xp->applied||magitek_battle_check_end(s)!=MG_END_VICTORY)return -1;
 MagitekState stage=*s;uint8_t *w=stage.wram;MagitekVictoryReceipt r={0};
 /* Explicit boundaries: morph, cursed shield, special events, acquired items
  * awaiting graphics processing, and Doom Gaze are not synthesized. */
 if(w[0x3ebc]&8||w[0x64da]!=w[0x64db]||!(w[0x33fa]&128)||w[0x3a84]||w[0x3a85]||w[0x3a86]||!(w[0x300a]&128))return -2;
 unsigned formation=rd(w+0x3ed4),mask=w[0x3a74];
 if(mask&0xf0||!mask||xp->survivors!=w[0x3a76]||rd24(w+0x1860)!=xp->gil_after)return -1;
 r.magic_points=formation<512?t->magic_points[formation]:0;
 if(w[0x2f30]||w[0x2f31]||w[0x2f32]||w[0x2f33])return -2;
 if(sync_party(w))return -1;
 for(int i=3;i>=0;i--){
  unsigned x=2u*(unsigned)i;if(!(mask&(1u<<i)))continue;
  unsigned p=rd(w+0x3010+x),id=w[0x3ed8+x];
  if(id>=16||p>=16*37||p%37||rd24(w+0x1611+p)!=xp->exp_after[i])return -1;
  uint8_t *c=w+0x1600+p;unsigned esp=c[30];
  if(id<12){uint8_t *list=w+0x1a6e + 54*id;
   for(unsigned j=0;j<6;j++){unsigned item=c[31+j];if(item==255)continue;if(item==102)return -2;
    if(learn(list,t->items[30*item+4],t->items[30*item+3],r.magic_points))return -1;}
   if(esp<128){if(esp>=27)return -1;for(unsigned j=0;j<10;j+=2){unsigned sp=t->espers[11*esp+j+1];if(sp!=255&&learn(list,sp,t->espers[11*esp+j],r.magic_points))return -1;}}
  }
  if(levels(w,p,t,&r.levels[i]))return -1;
  if(id<12)for(unsigned j=0;j<54;j++)if(w[0x1a6e + 54*id+j]==128)w[0x1a6e + 54*id+j]=255;
 }
 /* C2:5F17: reverse enemy slot order, one Rand per qualifying monster. */
 for(int i=5;i>=0;i--){unsigned x=8+2u*(unsigned)i;if(!(w[0x3ee4+x]&0xc2))continue;
  unsigned id=rd(w+0x1ff9+x);if(id>=384)return -1;
  uint8_t roll=t->rng[++w[0xbe]],item=t->drops[4*id+(roll<32?2:3)];if(item==255)continue;
  unsigned j=0;while(j<r.count&&r.drops[j]!=item)j++;
  if(j==r.count){r.drops[j]=item;r.count++;}r.quantities[j]++;
 }
 for(unsigned i=0;i<r.count;i++)if(magitek_inventory_add(&stage,r.drops[i],r.quantities[i]))return -2;
 memcpy(w+0x1dc9,w+0x3eb4,20);
 if(!(w[0x2f4b]&2)&&formation<512){for(unsigned i=0;i<6;i++)if(rd(w+0x2001+2*i)<256){w[0x1ddd+formation/8]|=(uint8_t)(1u<<(formation%8));break;}}
 r.applied=1;*s=stage;*receipt=r;return 1;
}
int magitek_battle_return_field(MagitekState *s,const MagitekVictoryReceipt *r,int restored){
 if(!s||!r||!r->applied||restored!=1||s->mode!=MG_MODE_BATTLE)return -1;
 s->mode=MG_MODE_FIELD;return 1;
}
