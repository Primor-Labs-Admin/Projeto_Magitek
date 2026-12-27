/* Sonda da Bancada para estudar as telas do jogo: roda a ROM do usuario no LakeSnes e expoe memoria, video e
 * registradores de cada linha ao sonda.py. Compilacao: veja sonda.py. */
#include <stdbool.h>
#define ppu_runLine ppu_runLine_original
#include "ppu.c"
#undef ppu_runLine
#include "snes.h"
#include "cpu.h"
static Snes*g; int mascara=31; uint32_t img[224*256]; uint32_t linfo[225][24]; int quer;
void ppu_runLine(Ppu*p,int l){
  bright_now=bright_lut[p->brightness&15];
  if(quer&&l<=224){ uint32_t*o=linfo[l];int k=0;o[k++]=p->mode|p->bg3priority<<4|p->forcedBlank<<5|p->brightness<<8;
    for(int i=0;i<5;i++)o[k++]=p->layer[i].mainScreenEnabled|p->layer[i].subScreenEnabled<<1|p->layer[i].mainScreenWindowed<<2|p->layer[i].subScreenWindowed<<3;
    for(int i=0;i<4;i++){o[k++]=p->bgLayer[i].hScroll|p->bgLayer[i].vScroll<<16;o[k++]=p->bgLayer[i].tilemapAdr|p->bgLayer[i].tileAdr<<16;}
    o[k++]=p->window1left|p->window1right<<8|p->window2left<<16|p->window2right<<24; o[k++]=p->clipMode|p->preventMathMode<<4|p->addSubscreen<<8|p->subtractColor<<9|p->halfColor<<10;
    int m=0;for(int i=0;i<6;i++)m|=p->mathEnabled[i]<<i;o[k++]=m;o[k++]=p->fixedColorR|p->fixedColorG<<8|p->fixedColorB<<16;
    Layer s[5];memcpy(s,p->layer,sizeof s);
    for(int i=0;i<5;i++)if(!(mascara>>i&1))p->layer[i].mainScreenEnabled=p->layer[i].subScreenEnabled=0;
    ppu_runLine_original(p,l);
    memcpy(p->layer,s,sizeof s);
    uint32_t*d=(uint32_t*)&p->pixelBuffer[((l-1)+(p->evenFrame?0:239))*2048];
    for(int x=0;x<256;x++)img[(l-1)*256+x]=d[x*2+1];
    return;}
  ppu_runLine_original(p,l);
}
int s_rom(uint8_t*d,int n){g=snes_init();return snes_loadRom(g,d,n);}
int s_load(uint8_t*d,int n){if(!snes_loadState(g,d,n))return 0;bool r=g->fastMem;uint8_t b=g->openBus;g->fastMem=!r;snes_write(g,0x420d,r);g->openBus=b;return 1;}
int s_save(uint8_t*d){return snes_saveState(g,d);}
void s_run(uint32_t m,int n){while(n--){for(int b=0;b<12;b++)snes_setButtonState(g,1,b,m>>b&1);snes_runFrame(g);}}
uint8_t*s_ram(void){return g->ram;} uint16_t*s_vram(void){return g->ppu->vram;} uint16_t*s_oam(void){return g->ppu->oam;} uint8_t*s_hoam(void){return g->ppu->highOam;} uint16_t*s_cg(void){return g->ppu->cgram;}
int s_objsize(void){return g->ppu->objSize;}
