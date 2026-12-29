#ifndef GAME_H
#define GAME_H

#include <gb/gb.h>
#include <stdint.h>
#include <stdbool.h>
#include "music.h"

/* Stesso ordine delle icone in tools/make_tiles.py */
enum {
    ING_FARINA, ING_ACQUA, ING_LIEVITO, ING_SALE,
    ING_UOVA, ING_ZUCCHERO, ING_BURRO, ING_CACAO,
    PRD_PAGNOTTA, PRD_PANE_SALE, PRD_BRIOCHE,
    PRD_CIAMBELLA, PRD_TORTA_CACAO, PRD_TORTA_FESTA,
    ITEM_IMPASTO,
    ITEM_NONE = 0xFF
};

#define MAX_INGREDIENTS 6u
#define LIVES 3u

typedef struct {
    const char *name;               /* max 11 caratteri */
    const char *story;              /* testo prima del livello */
    uint8_t product;                /* PRD_* */
    bool is_cake;                   /* torta: ordine obbligato, si mescola */
    uint8_t count;                  /* quanti ingredienti */
    uint8_t recipe[MAX_INGREDIENTS];
    uint8_t orders;                 /* quante volte va preparata */
    uint8_t seconds;                /* tempo per ogni ordine (max 99) */
    uint8_t kneads;                 /* colpi per impastare (max 32) */
    uint8_t zone;                   /* larghezza zona di cottura, in tile */
    uint8_t speed;                  /* velocita' cursore forno, px/frame */
} level_t;

/* levels.c */
extern const level_t levels[];
extern const uint8_t level_count;
extern const char *const ingredient_names[];

/* story.c */
extern const char story_intro1[], story_intro2[], story_rules[], story_cakes[];
extern const char story_end1[], story_end2[];

/* game.c: true se il livello e' superato */
bool play_level(uint8_t index);

/* gfx.c */
extern uint8_t keys, keys_new;
void gfx_init(void);
void gfx_load_game_tiles(void);
void next_frame(void);              /* aspetta il vblank e legge i tasti */
void hide_sprites(void);
void clear_screen(void);
void put_tile(uint8_t x, uint8_t y, uint8_t t);
void text(uint8_t x, uint8_t y, const char *s);
void text_center(uint8_t y, const char *s);
void number2(uint8_t x, uint8_t y, uint8_t n);
void draw_icon(uint8_t x, uint8_t y, uint8_t icon);
void draw_station(uint8_t x, uint8_t y, uint8_t first_tile);
void story_page(const char *s);

/* sound.c */
void sound_init(void);
void sfx_pick(void);
void sfx_ok(void);
void sfx_error(void);
void sfx_knead(void);
void sfx_tick(void);
void jingle_win(void);
void jingle_lose(void);

/* save.c: progressi nella RAM della cartuccia (MBC5) */
uint8_t save_load(void);
void save_store(uint8_t level);

#endif
