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
