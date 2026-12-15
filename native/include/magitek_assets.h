#ifndef MAGITEK_ASSETS_H
#define MAGITEK_ASSETS_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* MGAS1: immutable local pack. Directory contains unique type/id pairs.
 * Trailer hashes all preceding bytes; corruption check, not authentication.
 * Caller owns byte buffer; it must remain immutable during lookup.
 * Success 1, otherwise 0. Get does not return a pointer on failure. */
int magitek_assets_validate(const uint8_t *data,size_t size);
const uint8_t *magitek_asset_get(const uint8_t *data,size_t size,uint32_t type,uint32_t id,size_t *len);
/* Batch lookup: validates immutable container once, matches exact sizes,
 * commits pointers only if every request is satisfied. Up to 32 requests. */
typedef struct { uint32_t type,id; size_t length; const uint8_t *data; } MagitekAssetSection;
int magitek_asset_get_many(const uint8_t *data,size_t size,MagitekAssetSection *sections,size_t count);

/* Select one fixed-size typed row. Type IDs defined in tools/import_shared_assets.py. */
int magitek_asset_record(const uint8_t *data,size_t size,uint32_t type,unsigned index,uint8_t *out,size_t capacity);
#ifdef __cplusplus
}
#endif
#endif
