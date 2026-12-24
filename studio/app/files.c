/* See files.h. SPDX-License-Identifier: MIT */
#include "files.h"
#include "ow_bytes.h"
#include "ow_crc.h"
#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#include <io.h>
#define MAKE_DIR(p) _mkdir(p)
#define DROP_DIR(p) _rmdir(p)
/* a link or a mount: never gone into, never deleted through */
static int is_link(const char *p) { DWORD a = GetFileAttributesA(p); return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_REPARSE_POINT); }
#else
#include <unistd.h>
#define MAKE_DIR(p) mkdir(p, 0777)
#define DROP_DIR(p) rmdir(p)
static int is_link(const char *p) { struct stat s; return !lstat(p, &s) && S_ISLNK(s.st_mode); }
#endif
#define DEEP 12
#define MARK "made-by-studio-x"

int fs_is_dir(const char *p) { struct stat s; return !stat(p, &s) && S_ISDIR(s.st_mode); }
int fs_is_file(const char *p) { struct stat s; return !stat(p, &s) && S_ISREG(s.st_mode); }
int fs_make(const char *p) { MAKE_DIR(p); return fs_is_dir(p); }

static int join(char out[FS_PATH], const char *a, const char *b) { return snprintf(out, FS_PATH, "%s/%s", a, b) < FS_PATH; }
static int dots(const char *n) { return !strcmp(n, ".") || !strcmp(n, ".."); }

static void empty(const char *path, int deep)
{
    char p[FS_PATH];
    struct dirent *e;
    DIR *d = opendir(path);
    if (!d) return;
    while ((e = readdir(d)) != NULL) {
        if (dots(e->d_name) || !join(p, path, e->d_name) || is_link(p)) continue;
        if (!fs_is_dir(p)) remove(p);
        else if (deep < DEEP) { empty(p, deep + 1); DROP_DIR(p); }
    }
    closedir(d);
}
void fs_empty(const char *path) { if (!is_link(path)) empty(path, 0); }
int fs_remove_tree(const char *path) { fs_empty(path); DROP_DIR(path); return !fs_is_dir(path); }

int fs_scratch(const char *path)
{
    char m[FS_PATH];
    FILE *f;
    if (!join(m, path, MARK) || is_link(path)) return 0;
    if (fs_is_dir(path) && !fs_is_file(m)) return 0;
    if (!fs_make(path)) return 0;
    fs_empty(path);
    f = fopen(m, "wb");
    return f && !fclose(f);
}
void fs_drop_scratch(const char *path)
{
    char m[FS_PATH];
    if (join(m, path, MARK) && fs_is_file(m)) fs_remove_tree(path);
}

static int copy_file(const char *from, const char *to, uint32_t *room)
{
    static uint8_t b[65536];
    FILE *a = fopen(from, "rb"), *z;
    size_t n;
    int ok = 1;
    if (!a) return 0;
    if (!(z = fopen(to, "wb"))) { fclose(a); return 0; }
    while (ok && (n = fread(b, 1, sizeof(b), a)) > 0) {
        if (n > *room) ok = 0;
        else { *room -= (uint32_t)n; ok = fwrite(b, 1, n, z) == n; }
    }
    ok &= !ferror(a);
    fclose(a);
    return !fclose(z) && ok;
}
int fs_copy_file(const char *from, const char *to) { uint32_t room = 0xFFFFFFFFu; return copy_file(from, to, &room); }
static int copy_tree(const char *from, const char *to, uint32_t *room, int deep)
{
    char a[FS_PATH], b[FS_PATH];
    struct dirent *e;
    DIR *d;
    int ok = 1;
    if (deep > DEEP || !fs_make(to) || !(d = opendir(from))) return 0;
    while (ok && (e = readdir(d)) != NULL) {
        if (dots(e->d_name)) continue;
        if (!join(a, from, e->d_name) || !join(b, to, e->d_name)) ok = 0;
        else if (is_link(a)) continue;
        else ok = fs_is_dir(a) ? copy_tree(a, b, room, deep + 1) : copy_file(a, b, room);
    }
    closedir(d);
    return ok;
}
int fs_copy_tree(const char *from, const char *to, uint32_t most) { return copy_tree(from, to, &most, 0); }

int fs_list(const char *path, int folders, int i, char *name, size_t n)
{
    char p[FS_PATH];
    struct dirent *e;
    DIR *d = opendir(path);
    int found = 0;
    while (d && !found && (e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.' || strlen(e->d_name) >= n || !join(p, path, e->d_name)) continue;
        if (fs_is_dir(p) != !!folders || i--) continue;
        strcpy(name, e->d_name);
        found = 1;
    }
    if (d) closedir(d);
    return found;
}

/* ---------------------------------------------------------------- zip */
int zip_start(Zip *z, const char *path)
{
    memset(z, 0, sizeof(*z));
    return (z->f = fopen(path, "wb")) != NULL;
}
void zip_file(Zip *z, const char *name, const void *data, size_t n)
{
    uint8_t h[46];
    size_t len = strlen(name);
    long at = z->f ? ftell(z->f) : -1;
    if (z->bad || at < 0 || n > 0x3FFFFFFF || at > 0x3FFFFFFF || z->n >= 65000) { z->bad = 1; return; }
    if (z->dir_n + sizeof(h) + len > z->dir_max) {
        size_t m = z->dir_max * 2 + 4096 + len;
        uint8_t *q = (uint8_t *)realloc(z->dir, m);
        if (!q) { z->bad = 1; return; }
        z->dir = q; z->dir_max = m;
    }
    memset(h, 0, sizeof(h));                              /* the entry in the list; the file's own header is its middle */
    ow_w32(h, 0x02014B50); h[4] = 20; h[6] = 20;
    ow_w16(h + 12, 0); ow_w16(h + 14, 0x21);              /* 1 January 1980: what.txt has the real date */
    ow_w32(h + 16, ow_crc32(0, data, n)); ow_w32(h + 20, (uint32_t)n); ow_w32(h + 24, (uint32_t)n);
    ow_w16(h + 28, (uint16_t)len);
    ow_w32(h + 42, (uint32_t)at);
    memcpy(z->dir + z->dir_n, h, sizeof(h)); z->dir_n += sizeof(h);
    memcpy(z->dir + z->dir_n, name, len); z->dir_n += len;
    z->n++;
    if (fwrite("PK\3\4", 1, 4, z->f) != 4 || fwrite(h + 6, 1, 26, z->f) != 26 || fwrite(name, 1, len, z->f) != len
        || (n && fwrite(data, 1, n, z->f) != n)) z->bad = 1;
}
static uint8_t *whole(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    uint8_t *b = NULL;
    long len;
    if (!f) return NULL;
    if (!fseek(f, 0, SEEK_END) && (len = ftell(f)) >= 0 && len < 0x3FFFFFFF && !fseek(f, 0, SEEK_SET) && (b = (uint8_t *)malloc((size_t)len + 1)) != NULL) {
        *n = (size_t)len;
        if (fread(b, 1, *n, f) != *n) { free(b); b = NULL; }
    }
    fclose(f);
    return b;
}
static void tree(Zip *z, const char *name, const char *from, int deep)
{
    char a[FS_PATH], b[FS_PATH];
    struct dirent *e;
    DIR *d = opendir(from);
    if (!d || deep > DEEP) { z->bad = 1; if (d) closedir(d); return; }
    while ((e = readdir(d)) != NULL) {
        if (dots(e->d_name)) continue;
        if (!join(a, from, e->d_name) || !join(b, name, e->d_name)) { z->bad = 1; continue; }
        if (is_link(a)) continue;
        if (fs_is_dir(a)) tree(z, b, a, deep + 1);
        else {
            size_t n = 0;
            uint8_t *p = whole(a, &n);
            if (p) zip_file(z, b, p, n); else z->bad = 1;
            free(p);
        }
    }
    closedir(d);
}
void zip_tree(Zip *z, const char *name, const char *from) { tree(z, name, from, 0); }
int zip_end(Zip *z)
{
    uint8_t e[22] = { 'P', 'K', 5, 6 };
    long at = ftell(z->f);
    ow_w16(e + 8, (uint16_t)z->n); ow_w16(e + 10, (uint16_t)z->n);
    ow_w32(e + 12, (uint32_t)z->dir_n); ow_w32(e + 16, (uint32_t)at);
    if (at < 0 || fwrite(z->dir, 1, z->dir_n, z->f) != z->dir_n || fwrite(e, 1, sizeof(e), z->f) != sizeof(e)) z->bad = 1;
    if (fclose(z->f)) z->bad = 1;
    free(z->dir);
    z->f = NULL; z->dir = NULL;
    return !z->bad;
}
int zip_take(const char *path, const char *want, const char *to)
{
    size_t n = 0, at = 0, w = strlen(want);
    uint8_t *b = whole(path, &n);
    int got = 0;
    while (b && got >= 0 && at + 30 <= n && !memcmp(b + at, "PK\3\4", 4)) {
        uint32_t size = ow_r32(b + at + 18), len = ow_r16(b + at + 26), more = ow_r16(b + at + 28);
        const uint8_t *data = b + at + 30 + len + more;
        char name[FS_PATH], p[FS_PATH], *s;
        FILE *f;
        if (ow_r16(b + at + 6) & 8 || ow_r16(b + at + 8) || size != ow_r32(b + at + 22) || len >= sizeof(name)
            || (uint64_t)at + 30 + len + more + size > n || ow_crc32(0, data, size) != ow_r32(b + at + 14)) { got = -1; break; }
        memcpy(name, b + at + 30, len);
        name[len] = 0;
        at += 30 + len + more + size;
        if (strncmp(name, want, w) || !name[w]) continue;
        /* never out of its folder */
        if (strstr(name, "..") || strchr(name, ':') || strchr(name, '\\') || strstr(name, "//") || !join(p, to, name + w)) { got = -1; break; }
        for (s = p + strlen(to) + 1; (s = strchr(s, '/')) != NULL; *s++ = '/') { *s = 0; fs_make(p); }
        if (!(f = fopen(p, "wb"))) { got = -1; break; }
        got += fwrite(data, 1, size, f) == size;
        if (fclose(f)) got = -1;
    }
    if (!b || (n >= 4 && memcmp(b, "PK\3\4", 4)) || n < 4) got = -1;
    free(b);
    return got;
}
