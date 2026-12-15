#ifndef MAGITEK_PERSISTENCE_H
#define MAGITEK_PERSISTENCE_H
#include "magitek.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Raw 8 KiB SRAM transport, not semantic save validation. Linux only.
 * Path must be absolute. Read: 1 success, 0 absent, -1 error.
 * Store: 1 success, 0 refusal/error, -1 unsupported platform.
 * Per-operation exclusive lock; not a lifetime game session lock. */
int magitek_sram_read_file(MagitekState *s,const char *path);
int magitek_sram_store_file(const MagitekState *s,const char *path);
#ifdef __cplusplus
}
#endif
#endif
