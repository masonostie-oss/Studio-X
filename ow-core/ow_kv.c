/* SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <string.h>
#include "ow_kv.h"
#include "ow_log.h"

void ow_kv_clear(OwKv *kv) { kv->n = 0; }

static int find(const OwKv *kv, const char *key)
{
    int i;
    for (i = 0; i < kv->n; i++) if (!strcmp(kv->key[i], key)) return i;
    return -1;
}

int ow_kv_set(OwKv *kv, const char *key, const char *val)
{
    size_t kl = strlen(key), vl = strlen(val);
    int i;
    if (!kl || kl >= OW_KV_KEY || vl >= OW_KV_VAL || strchr(key, '=') || strpbrk(key, "\r\n") || strpbrk(val, "\r\n"))
        return 0;
    i = find(kv, key);
    if (i < 0) {
        if (kv->n >= OW_KV_MAX) return 0;
        i = kv->n++;
        memcpy(kv->key[i], key, kl + 1);
    }
    memcpy(kv->val[i], val, vl + 1);
    return 1;
}

int ow_kv_set_int(OwKv *kv, const char *key, int v)
{
    char b[16];
    snprintf(b, sizeof(b), "%d", v);
    return ow_kv_set(kv, key, b);
}

int ow_kv_set_hex(OwKv *kv, const char *key, uint32_t v)
{
    char b[16];
    snprintf(b, sizeof(b), "%lx", (unsigned long)v);
    return ow_kv_set(kv, key, b);
}

void ow_kv_remove(OwKv *kv, const char *key)
{
    int i = find(kv, key);
    if (i < 0) return;
    kv->n--;
    memmove(kv->key[i], kv->key[i + 1], (size_t)(kv->n - i) * OW_KV_KEY);
    memmove(kv->val[i], kv->val[i + 1], (size_t)(kv->n - i) * OW_KV_VAL);
}

const char *ow_kv_get(const OwKv *kv, const char *key)
{
    int i = find(kv, key);
    return i < 0 ? NULL : kv->val[i];
}

/* strict whole-value parse: optional '-', then digits in base 10 or 16, nothing after. 1 = ok */
static int parse(const char *s, int base, int neg_ok, long long *out)
{
    long long v = 0;
    int neg = 0, digits = 0;
    if (!s) return 0;
    if (neg_ok && *s == '-') { neg = 1; s++; }
    for (; *s; s++) {
        int d;
        if (*s >= '0' && *s <= '9') d = *s - '0';
        else if (base == 16 && *s >= 'a' && *s <= 'f') d = *s - 'a' + 10;
        else if (base == 16 && *s >= 'A' && *s <= 'F') d = *s - 'A' + 10;
        else return 0;
        v = v * base + d;
        if (v > 0xFFFFFFFFll) return 0;
        digits++;
    }
    if (!digits) return 0;
    *out = neg ? -v : v;
    return 1;
}

int ow_kv_int(const OwKv *kv, const char *key, int def, int lo, int hi)
{
    long long v;
    if (!parse(ow_kv_get(kv, key), 10, 1, &v) || v < lo || v > hi) return def;
    return (int)v;
}

int ow_kv_bool(const OwKv *kv, const char *key, int def)
{
    long long v;
    if (!parse(ow_kv_get(kv, key), 10, 1, &v)) return def;
    return v != 0;
}

uint32_t ow_kv_hex(const OwKv *kv, const char *key, uint32_t def, uint32_t mask)
{
    long long v;
    if (!parse(ow_kv_get(kv, key), 16, 0, &v)) return def;
    return (uint32_t)v & mask;
}

int ow_kv_load(OwKv *kv, const char *path)
{
    char line[OW_KV_KEY + OW_KV_VAL + 8], tmp[300];
    FILE *f = fopen(path, "r");
    kv->n = 0;
    if (!f && strlen(path) + 5 <= sizeof(tmp)) {    /* cut between Windows' remove and rename: the new file is whole */
        snprintf(tmp, sizeof(tmp), "%s.tmp", path);
        f = fopen(tmp, "r");
    }
    if (!f) return 0;
    while (fgets(line, sizeof(line), f)) {
        char *eq, *end;
        size_t len = strlen(line);
        if (len == sizeof(line) - 1 && line[len - 1] != '\n') {      /* too long: skip the rest of that line */
            int c;
            while ((c = fgetc(f)) != EOF && c != '\n') {}
            continue;
        }
        end = line + len;
        while (end > line && (end[-1] == '\n' || end[-1] == '\r')) *--end = 0;
        eq = strchr(line, '=');
        if (!eq || eq == line) continue;
        *eq = 0;
        ow_kv_set(kv, line, eq + 1);
    }
    fclose(f);
    return 1;
}

int ow_kv_save(const OwKv *kv, const char *path)
{
    char tmp[300], line[OW_KV_KEY + OW_KV_VAL + 4];
    FILE *f;
    int i, ok = 1;
    if (strlen(path) + 5 > sizeof(tmp)) return 0;
    snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    f = fopen(tmp, "wb");
    if (!f) return 0;
    for (i = 0; i < kv->n && ok; i++) {
        int n = snprintf(line, sizeof(line), "%s=%s\n", kv->key[i], kv->val[i]);
        ok = ow_put(f, line, (size_t)n);
    }
    if (!ow_flush_close(f) || !ok) { remove(tmp); return 0; }
    if (rename(tmp, path) != 0) {                  /* Windows won't rename over a file that is there */
        remove(path);
        if (rename(tmp, path) != 0) return 0;
    }
    return 1;
}
