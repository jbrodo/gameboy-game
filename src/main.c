#include "game.h"
#include "tiles.h"

static void title_icon(uint8_t id, uint8_t icon, uint8_t x, uint8_t y) {
    uint8_t t = id << 1;
    set_sprite_data(t, 4, tiles_bg + ((uint16_t)icon << 6));
    set_sprite_tile(id, t);
    set_sprite_tile(id + 1u, t + 2u);
    set_sprite_prop(id, S_PALETTE);
    set_sprite_prop(id + 1u, S_PALETTE);
    move_sprite(id, x + 8u, y + 16u);
    move_sprite(id + 1u, x + 16u, y + 16u);
}

/* Restituisce il livello da cui partire */
static uint8_t title_screen(void) {
    uint8_t i, saved = save_load();
    uint8_t choice = saved ? 1 : 0;

    music_play(&song_waltz);
    hide_sprites();
    clear_screen();
    DISPLAY_OFF;
    set_bkg_data(128, TILES_LOGO_COUNT, tiles_logo);
    set_bkg_tiles(0, 1, 20, LOGO_ROWS, map_logo);
    /* due file: l'hardware mostra al massimo 10 sprite 8x16 per riga */
    for (i = 0; i < 3; i++) {
        title_icon(i << 1, PRD_PAGNOTTA + i, 36u + i * 36u, 66);
        title_icon((i + 3u) << 1, PRD_CIAMBELLA + i, 36u + i * 36u, 84);
    }
    text(5, 13, "NUOVA PARTITA");
    if (saved) {
        text(5, 14, "CONTINUA LV.");
        put_tile(17, 14, 17u + saved);
    }
    text_center(16, "PREMI START");
    DISPLAY_ON;

    while (1) {
        put_tile(3, 13, choice == 0 ? '>' - 32 : 0);
        put_tile(3, 14, choice == 1 ? '>' - 32 : 0);
        next_frame();
        if (saved && (keys_new & (J_UP | J_DOWN))) {
            choice ^= 1u;
            sfx_tick();
        }
        if (keys_new & (J_START | J_A)) break;
    }
    sfx_ok();
    hide_sprites();
    clear_screen();
    DISPLAY_OFF;
    gfx_load_game_tiles();
    DISPLAY_ON;
    return choice ? saved : 0;
}

/* true = riprova, false = torna al titolo */
static bool game_over(void) {
    music_play(&song_waltz);
    clear_screen();
    text_center(5, "IL FORNO SI SPEGNE");
    text_center(7, "...PER STASERA");
    text_center(11, "A: RIPROVA");
    text_center(13, "B: TITOLO");
    while (1) {
        next_frame();
        if (keys_new & (J_A | J_START)) return true;
        if (keys_new & J_B) return false;
    }
}

static void level_done(uint8_t level) {
    clear_screen();
    text_center(5, "LIVELLO SUPERATO!");
    draw_icon(9, 8, levels[level].product);
    text_center(11, levels[level].name);
    jingle_win();
    text(12, 17, "A:AVANTI");
    do next_frame(); while (!(keys_new & (J_A | J_START)));
}

void main(void) {
    uint8_t level;
    bool retry;

    gfx_init();
    sound_init();

    while (1) {
        level = title_screen();
        if (level == 0) {
            story_page(story_intro1);
            story_page(story_intro2);
            story_page(story_rules);
        }
        retry = false;
        while (level < level_count) {
            if (!retry) {
                /* la prima torta apre il secondo capitolo */
                if (level && levels[level].is_cake && !levels[level - 1u].is_cake)
                    story_page(story_cakes);
                story_page(levels[level].story);
            }
            if (play_level(level)) {
                level_done(level);
                retry = false;
                level++;
                if (level < level_count) save_store(level);
            } else {
                retry = game_over();
                if (!retry) break;
            }
        }
        if (level == level_count) {
            save_store(0);
            story_page(story_end1);
            story_page(story_end2);
        }
    }
}
