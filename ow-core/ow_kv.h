/* ow-core settings files: plain key=value lines, one per setting, that a person can read and fix by hand.
 * Every getter checks its range and falls back to the default, so a damaged or hand-edited file can never put
 * the game in a state it can't handle. Keys this build doesn't know are kept and written back, so an older
 * build never wipes a newer build's settings. Saving writes a temporary file, syncs it to the disk or card,
 * then renames it over the old one: a power cut leaves the old file or the new one, never half of each.
 * From Voxel-X's settings.txt. SPDX-License-Identifier: MIT */
#ifndef OW_KV_H
#define OW_KV_H
#include <stdint.h>

#define OW_KV_MAX  96                 /* settings in one file */
#define OW_KV_KEY  32                 /* longest key + 1 */
#define OW_KV_VAL  64                 /* longest value + 1 */

typedef struct {
    int n;
    char key[OW_KV_MAX][OW_KV_KEY];
    char val[OW_KV_MAX][OW_KV_VAL];
} OwKv;                               /* about 9 KB: keep one, not one per frame */

void ow_kv_clear(OwKv *kv);
/* 1 = the file was read (lines that don't fit or have no '=' are skipped); 0 = no file, kv left empty */
int  ow_kv_load(OwKv *kv, const char *path);
/* atomic save as above; 1 = on disk */
int  ow_kv_save(const OwKv *kv, const char *path);

/* NULL when the key is missing */
const char *ow_kv_get(const OwKv *kv, const char *key);
/* decimal in lo..hi, else def */
int      ow_kv_int(const OwKv *kv, const char *key, int def, int lo, int hi);
/* 0 or 1 (any non-zero number counts as 1), else def */
int      ow_kv_bool(const OwKv *kv, const char *key, int def);
/* hexadecimal, masked with mask (for bit sets like achievements) */
uint32_t ow_kv_hex(const OwKv *kv, const char *key, uint32_t def, uint32_t mask);

/* 0 when the file is full or the key or value is too long; values may not hold a line break */
int ow_kv_set(OwKv *kv, const char *key, const char *val);
int ow_kv_set_int(OwKv *kv, const char *key, int v);
int ow_kv_set_hex(OwKv *kv, const char *key, uint32_t v);
void ow_kv_remove(OwKv *kv, const char *key);
#endif
