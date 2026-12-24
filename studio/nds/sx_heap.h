/* Put in front of every file of the game (gcc -include): its malloc is counted against the DSi's memory, and main is
 * renamed so the app can run it. SPDX-License-Identifier: MIT */
#ifndef SX_HEAP_H
#define SX_HEAP_H
#include <stdlib.h>
void *sx_malloc(size_t n);
void *sx_calloc(size_t n, size_t m);
void *sx_realloc(void *p, size_t n);
void  sx_free(void *p);
#define malloc(n) sx_malloc(n)
#define calloc(n, m) sx_calloc(n, m)
#define realloc(p, n) sx_realloc(p, n)
#define free(p) sx_free(p)
#define main sx_game_main
#endif
