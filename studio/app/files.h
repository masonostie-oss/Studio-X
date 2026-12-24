/* Folders and zip files for replays and bug reports. Deleting only ever happens inside a folder Studio-X made.
 * SPDX-License-Identifier: MIT */
#ifndef SX_FILES_H
#define SX_FILES_H
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define FS_PATH 420
int  fs_is_dir(const char *path);
int  fs_is_file(const char *path);
int  fs_make(const char *path);               /* one folder; 1 = it is there now */
/* a scratch folder, made or emptied, with a mark in it. One there already without the mark is left alone: 0 */
int  fs_scratch(const char *path);
void fs_drop_scratch(const char *path);       /* and gone again, if it has the mark */
int  fs_copy_file(const char *from, const char *to);
/* everything in a folder, into a new one. 0 = something could not be copied, or it is over most bytes */
int  fs_copy_tree(const char *from, const char *to, uint32_t most);
void fs_empty(const char *path);              /* a folder's contents; links are never followed */
int  fs_remove_tree(const char *path);        /* 1 = gone */
/* the i-th folder (or file) in path, in no order; name is n bytes. 0 past the last */
int  fs_list(const char *path, int folders, int i, char *name, size_t n);

/* a .zip, nothing squeezed, so it needs no library and opens anywhere */
typedef struct {
    FILE *f;
    int n, bad;
    uint8_t *dir;                             /* the list of files, written at the end */
    size_t dir_n, dir_max;
} Zip;
int  zip_start(Zip *z, const char *path);
void zip_file(Zip *z, const char *name, const void *data, size_t n);
void zip_tree(Zip *z, const char *name, const char *from);    /* a folder, as name/... */
int  zip_end(Zip *z);                         /* 1 = all of it was written */
/* takes the files under want (a folder name with its '/') out of a zip made by zip_start, into the folder to. Gives how many,
 * -1 if it is not such a zip or is damaged */
int  zip_take(const char *path, const char *want, const char *to);
#endif
