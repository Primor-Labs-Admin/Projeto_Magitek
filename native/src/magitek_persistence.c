#define _GNU_SOURCE
#include "magitek_persistence.h"
#if defined(__linux__)
#include "shared/ct_sram_io.h"
/* Check the backup even if the primary is missing. Never silently replace
 * damaged backups or operate on a symlink. Restrict to caller-owned files. */
static int safe_target(const char *path){
    struct stat st;if(lstat(path,&st))return errno==ENOENT;
    return S_ISREG(st.st_mode)&&st.st_uid==geteuid()&&st.st_nlink==1&&st.st_size==(off_t)MAGITEK_SRAM_SIZE;
}
int magitek_sram_read_file(MagitekState *s,const char *path){
    if(!s||!path||!CT_PATH_IS_ABS(path))return -1;
    int fd=CtSramLock(path);if(fd<0)return -1;
    uint8_t buf[MAGITEK_SRAM_SIZE];int r=-1;
    if(safe_target(path))r=CtSramRead(path,buf,sizeof buf);
    if(r==1)memcpy(s->sram,buf,sizeof buf);
    close(fd);return r;
}
int magitek_sram_store_file(const MagitekState *s,const char *path){
    if(!s||!path||!CT_PATH_IS_ABS(path))return 0;
    char backup[4096];int k=snprintf(backup,sizeof backup,"%s.bak",path);
    if(k<0||k>=(int)sizeof backup)return 0;
    int fd=CtSramLock(path);if(fd<0)return 0;
    int r=safe_target(path)&&safe_target(backup)&&CtSramStore(path,s->sram,MAGITEK_SRAM_SIZE);
    close(fd);return r;
}
#else
int magitek_sram_read_file(MagitekState *s,const char *path){(void)s;(void)path;return -1;}
int magitek_sram_store_file(const MagitekState *s,const char *path){(void)s;(void)path;return -1;}
#endif

#include <string.h>
/* C3:151D-1595,19D1-19F7,7083. Physical save transport remains separate. */
/* Carry from the high-byte ADC is carried into the next low-byte ADC.
 * Do not replace with an ordinary modulo sum at overflow. */
static unsigned save_sum(const uint8_t *p){
 unsigned sum=0,carry=0;for(unsigned i=0;i<0x9fe;i++){unsigned n=sum+p[i]+carry;sum=n&0xffffu;carry=n>>16;}return sum;
}
static unsigned save_rd(const uint8_t *p){return p[0]|((unsigned)p[1]<<8);}
static void save_wr(uint8_t *p,unsigned v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
int magitek_save_slot_valid(const MagitekState *s,unsigned slot){
 if(!s||slot<1||slot>3)return -1;
 int marker=0;for(unsigned i=0x1ff8;i<0x2000;i+=2)if(save_rd(s->sram+i)==0xe41b)marker=1;
 const uint8_t *p=s->sram+(slot-1)*0xa00;unsigned sum=save_sum(p);
 return marker&&sum&&sum==save_rd(p+0x9fe);
}
int magitek_save_slot_encode(MagitekState *s,unsigned slot){
 if(!s||!s->initialized||slot<1||slot>3||(s->mode!=MG_MODE_FIELD&&s->mode!=MG_MODE_MENU)||s->wram[0x56]||s->wram[0x84])return -1;
 MagitekState staged=*s;uint8_t *w=staged.wram;
 save_wr(w+0x1dc7,save_rd(w+0x1dc7)+1);
 memcpy(w+0x1863,w+0x21b,3);memcpy(w+0x1fa8,w+0x1188,24);
 unsigned sum=save_sum(w+0x1600);if(!sum)return -1;
 save_wr(w+0x1ffe,sum);memcpy(staged.sram+(slot-1)*0xa00,w+0x1600,0xa00);
 staged.sram[0x1ff0]=(uint8_t)slot;for(unsigned i=0x1ff8;i<0x2000;i+=2)save_wr(staged.sram+i,0xe41b);
 *s=staged;return 1;
}
/* Load only the original save mirror and timers, not a fabricated field map.
 * Loading is a separate boot/menu operation; caller must initialize field. */
int magitek_save_slot_decode(MagitekState *s,unsigned slot){
 if(!s||s->mode==MG_MODE_BATTLE)return -1;
 int valid=magitek_save_slot_valid(s,slot);if(valid!=1)return valid;
 memcpy(s->wram+0x1600,s->sram+(slot-1)*0xa00,0xa00);
 memcpy(s->wram+0x1188,s->wram+0x1fa8,24);return 1;
}
