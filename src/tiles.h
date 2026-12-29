/* GENERATO da tools/make_tiles.py: non modificare a mano. */
#ifndef TILES_H
#define TILES_H
#include <stdint.h>

#define TILES_BG_COUNT 91u
#define TILES_PLAYER_COUNT 18u
#define TILES_LOGO_COUNT 70u
#define LOGO_ROWS 7u

/* Icona i (16x16): tile T_ICONS + i*4, ordine alto/basso per colonna */
#define T_ICONS 128u
#define T_TABLE 188u
#define T_COUNTER 196u
#define T_OVEN 204u
#define T_FLOOR 212u
#define T_WALL 213u
#define T_HEART 214u
#define T_HEART0 215u
#define T_CHECK 216u
#define T_BAR0 217u
#define T_BAR1 218u
#define S_DOWN 0u
#define S_UP 4u
#define S_SIDE1 8u
#define S_SIDE2 12u
#define S_CURSOR 16u

extern const uint8_t tiles_bg[];
extern const uint8_t tiles_player[];
extern const uint8_t tiles_logo[];
extern const uint8_t map_logo[];

#endif
