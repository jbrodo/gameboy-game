#include "game.h"
#include "tiles.h"
#include <gbdk/font.h>

uint8_t keys, keys_new;

void gfx_load_game_tiles(void) {
    set_bkg_data(T_ICONS, TILES_BG_COUNT, tiles_bg);
    set_sprite_data(0, TILES_PLAYER_COUNT, tiles_player);
}

void gfx_init(void) {
    DISPLAY_OFF;
    font_init();
    font_load(font_ibm);            /* tile 0-95: caratteri ASCII 32-127 */
    SPRITES_8x16;
    BGP_REG = 0xE4;
    OBP0_REG = 0xE0;                /* giocatore: colore 1 = bianco */
    OBP1_REG = 0xE4;                /* oggetti: grigi normali */
    hide_sprites();
    clear_screen();
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
}

void next_frame(void) {
    uint8_t old = keys;
    vsync();
    keys = joypad();
    keys_new = keys & (uint8_t)~old;
    if (keys_new & J_SELECT) music_toggle();
}

void hide_sprites(void) {
    uint8_t i;
    for (i = 0; i < 40; i++) move_sprite(i, 0, 0);
}

void clear_screen(void) {
    fill_bkg_rect(0, 0, 20, 18, 0);
}

void put_tile(uint8_t x, uint8_t y, uint8_t t) {
    set_bkg_tile_xy(x, y, t);
}

void text(uint8_t x, uint8_t y, const char *s) {
    while (*s) set_bkg_tile_xy(x++, y, (uint8_t)*s++ - 32u);
}

void text_center(uint8_t y, const char *s) {
    uint8_t n = 0;
    while (s[n]) n++;
    text((20u - n) >> 1, y, s);
}

void number2(uint8_t x, uint8_t y, uint8_t n) {
    put_tile(x, y, 16u + n / 10u);
    put_tile(x + 1u, y, 16u + n % 10u);
}

void draw_icon(uint8_t x, uint8_t y, uint8_t icon) {
    uint8_t t = T_ICONS + (icon << 2);
    put_tile(x, y, t);
    put_tile(x, y + 1u, t + 1u);
    put_tile(x + 1u, y, t + 2u);
    put_tile(x + 1u, y + 1u, t + 3u);
}

void draw_station(uint8_t x, uint8_t y, uint8_t t) {
    uint8_t i;
    for (i = 0; i < 4; i++) {
        put_tile(x + i, y, t++);
        put_tile(x + i, y + 1u, t++);
    }
}

/* Pagina di testo a macchina da scrivere. A: tutto subito, poi avanti. */
void story_page(const char *s) {
    uint8_t x = 1, y = 2;
    bool fast = false;
    music_play(&song_waltz);
    hide_sprites();
    clear_screen();
    while (*s) {
        if (*s == '\n') {
            x = 1;
            y++;
        } else {
            put_tile(x++, y, (uint8_t)*s - 32u);
            if (!fast) {
                next_frame();
                if (keys_new & (J_A | J_START)) fast = true;
                if (!fast) next_frame();
                if (keys_new & (J_A | J_START)) fast = true;
            }
        }
        s++;
    }
    text(12, 17, "A:AVANTI");
    do next_frame(); while (!(keys_new & (J_A | J_START)));
    sfx_pick();
}
