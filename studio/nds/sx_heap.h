/* Put in front of every file of the game (gcc -include): its malloc is counted against the DSi's memory, main is renamed
 * so the app can run it, printf goes to the DSi's text console, and files go through a gate that can be shut, so looking
 * at a saved world can never change it. SPDX-License-Identifier: MIT */
#ifndef SX_HEAP_H
#define SX_HEAP_H
#include <stdlib.h>
#include <stdio.h>
void *sx_malloc(size_t n);
void *sx_calloc(size_t n, size_t m);
void *sx_realloc(void *p, size_t n);
void  sx_free(void *p);
#define malloc(n) sx_malloc(n)
#define calloc(n, m) sx_calloc(n, m)
#define realloc(p, n) sx_realloc(p, n)
#define free(p) sx_free(p)
FILE *sx_fopen(const char *path, const char *mode);
int   sx_remove(const char *path);
int   sx_rename(const char *from, const char *to);
int   sx_printf(const char *fmt, ...);
#define fopen(p, m) sx_fopen(p, m)
#define remove(p) sx_remove(p)
#define rename(a, b) sx_rename(a, b)
#define printf(...) sx_printf(__VA_ARGS__)
#define iprintf(...) sx_printf(__VA_ARGS__)
#define main sx_game_main
#endif
