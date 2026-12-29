#include "game.h"
#include "tiles.h"

/* Fasi di un ordine */
enum { PH_GATHER, PH_KNEAD, PH_DOUGH, PH_BAKE, PH_DELIVER };
enum { DIR_DOWN, DIR_UP, DIR_LEFT, DIR_RIGHT };

#define ST_TABLE   8u
#define ST_COUNTER 9u
#define ST_OVEN    10u
#define ST_COUNT   11u
#define ST_NONE    0xFFu

#define BAR_TILES 16u
#define MIN_Y 34u                   /* sotto la parete */
#define MAX_Y 120u
#define MAX_X 144u

/* Postazioni in tile: x, y, larghezza (altezza sempre 2).
   Le prime 8 seguono l'ordine degli ingredienti ING_*. */
static const uint8_t station[ST_COUNT][3] = {
    {  2, 4, 2 }, {  7, 4, 2 }, { 11, 4, 2 }, { 16, 4, 2 },
    {  2, 15, 2 }, { 7, 15, 2 }, { 11, 15, 2 }, { 16, 15, 2 },
    {  1, 9, 4 }, {  8, 9, 4 }, { 15, 9, 4 }
};

/* Non static: il test automatico le legge dalla RAM. */
uint8_t player_x, player_y, phase, carry, added, order_no, lives, seconds;
uint8_t zone_start, cursor, progress;

static const level_t *lv;
static uint8_t dir, anim, frames, msg_timer, last_side;
static bool cursor_back;

/* ---------- HUD ---------- */

static void message(const char *s) {
    fill_bkg_rect(0, 17, 20, 1, 0);
    text_center(17, s);
}

static void phase_message(void) {
    switch (phase) {
        case PH_GATHER:
            if (carry != ITEM_NONE) message("PORTA AL TAVOLO");
            else if (lv->is_cake)   message("SEGUI L'ORDINE");
            else                    message("PRENDI INGREDIENTI");
            break;
        case PH_KNEAD:
            message(lv->is_cake ? "MESCOLA: SIN/DES" : "IMPASTA: PREMI A");
            break;
        case PH_DOUGH:   message("ORA INFORNA!"); break;
        case PH_BAKE:    message("A NELLA ZONA SCURA"); break;
        case PH_DELIVER: message("AL BANCONE!"); break;
    }
}

static void flash_message(const char *s) {
    message(s);
    msg_timer = 70;
}

static void clear_panel(void) {
    fill_bkg_rect(0, 1, BAR_TILES, 2, 0);
}

static void draw_recipe(void) {
    uint8_t i, x = 0;
    clear_panel();
    for (i = 0; i < lv->count; i++) {
        if (added & (1u << i)) put_tile(x, 2, T_CHECK);
        else draw_icon(x, 1, lv->recipe[i]);
        x += 2;
    }
}

static void draw_progress(void) {
    uint8_t i, full = ((uint16_t)progress * BAR_TILES) / lv->kneads;
    for (i = 0; i < BAR_TILES; i++)
        put_tile(i, 1, i < full ? T_BAR1 : T_BAR0);
}

static void draw_status(void) {
    uint8_t i;
    for (i = 0; i < LIVES; i++)
        put_tile(17u + i, 1, i < lives ? T_HEART : T_HEART0);
    put_tile(17, 2, 16u + order_no + 1u);
    text(18, 2, "/");
    put_tile(19, 2, 16u + lv->orders);
}

static void draw_kitchen(uint8_t index) {
    uint8_t i;
    clear_screen();
    fill_bkg_rect(0, 3, 20, 1, T_WALL);
    fill_bkg_rect(0, 4, 20, 13, T_FLOOR);
    for (i = 0; i < 8; i++) draw_icon(station[i][0], station[i][1], i);
    draw_station(station[ST_TABLE][0], station[ST_TABLE][1], T_TABLE);
    draw_station(station[ST_COUNTER][0], station[ST_COUNTER][1], T_COUNTER);
    draw_station(station[ST_OVEN][0], station[ST_OVEN][1], T_OVEN);
    put_tile(0, 0, 17u + index);
    text(2, 0, lv->name);
    text(15, 0, "T:");
}

/* ---------- Giocatore ---------- */

static uint8_t station_at(uint8_t px, uint8_t py) {
    uint8_t i, x, y;
    for (i = 0; i < ST_COUNT; i++) {
        x = station[i][0] << 3;
        y = station[i][1] << 3;
        if (px >= x && px < (uint8_t)(x + (station[i][2] << 3))
            && py >= y && py < (uint8_t)(y + 16u))
            return i;
    }
    return ST_NONE;
}

/* Area di collisione: 12x12 pixel nella parte bassa dello sprite */
static bool can_stand(uint8_t x, uint8_t y) {
    if (x > MAX_X || y < MIN_Y || y > MAX_Y) return false;
    return station_at(x + 2u, y + 4u) == ST_NONE
        && station_at(x + 13u, y + 4u) == ST_NONE
        && station_at(x + 2u, y + 15u) == ST_NONE
        && station_at(x + 13u, y + 15u) == ST_NONE;
}

static uint8_t facing_station(void) {
    switch (dir) {
        case DIR_UP:   return station_at(player_x + 8u, player_y - 2u);
        case DIR_DOWN: return station_at(player_x + 8u, player_y + 21u);
        case DIR_LEFT:
            if (player_x < 4u) return ST_NONE;
            return station_at(player_x - 4u, player_y + 10u);
        default:       return station_at(player_x + 19u, player_y + 10u);
    }
}

static void step(uint8_t d) {
    uint8_t x = player_x, y = player_y;
    switch (d) {
        case DIR_UP:    y--; break;
        case DIR_DOWN:  y++; break;
        case DIR_LEFT:  x--; break;         /* da 0 va a 255: fuori area */
        case DIR_RIGHT: x++; break;
    }
    if (can_stand(x, y)) {
        player_x = x;
        player_y = y;
    }
}

static void walk(void) {
    uint8_t n = (frames & 1u) ? 2u : 1u;    /* 1,5 pixel per frame */
    if (!(keys & (J_UP | J_DOWN | J_LEFT | J_RIGHT))) {
        anim = 0;
        return;
    }
    anim++;
    if (keys & J_LEFT) dir = DIR_LEFT;
    else if (keys & J_RIGHT) dir = DIR_RIGHT;
    else if (keys & J_UP) dir = DIR_UP;
    else dir = DIR_DOWN;
    while (n--) {
        if (keys & J_LEFT) step(DIR_LEFT);
        else if (keys & J_RIGHT) step(DIR_RIGHT);
        if (keys & J_UP) step(DIR_UP);
        else if (keys & J_DOWN) step(DIR_DOWN);
    }
}

static void sprite16(uint8_t id, uint8_t t, bool flip, uint8_t prop,
                     uint8_t x, uint8_t y) {
    set_sprite_tile(id, flip ? t + 2u : t);
    set_sprite_tile(id + 1u, flip ? t : t + 2u);
    if (flip) prop |= S_FLIPX;
    set_sprite_prop(id, prop);
    set_sprite_prop(id + 1u, prop);
    move_sprite(id, x + 8u, y + 16u);
    move_sprite(id + 1u, x + 16u, y + 16u);
}

static void draw_sprites(void) {
    bool alt = (anim & 8u) != 0;
    switch (dir) {
        case DIR_DOWN: sprite16(2, S_DOWN, alt, 0, player_x, player_y); break;
        case DIR_UP:   sprite16(2, S_UP, alt, 0, player_x, player_y); break;
        default:
            sprite16(2, alt ? S_SIDE2 : S_SIDE1, dir == DIR_LEFT, 0,
                     player_x, player_y);
    }
    if (carry != ITEM_NONE)
        sprite16(0, T_ICONS + (carry << 2), false, S_PALETTE,
                 player_x, player_y - 13u);
    else {
        move_sprite(0, 0, 0);
        move_sprite(1, 0, 0);
    }
    if (phase == PH_BAKE) {
        set_sprite_tile(4, S_CURSOR);
        set_sprite_prop(4, 0);
        move_sprite(4, cursor + 8u, 32);
    } else
        move_sprite(4, 0, 0);
}

/* ---------- Regole ---------- */

static void start_order(void) {
    phase = PH_GATHER;
    carry = ITEM_NONE;
    added = 0;
    progress = 0;
    seconds = lv->seconds;
    frames = 0;
    msg_timer = 0;
    draw_recipe();
    draw_status();
    number2(17, 0, seconds);
    phase_message();
}

static void lose_life(const char *why) {
    uint8_t i;
    lives--;
    draw_status();
    message(why);
    move_sprite(4, 0, 0);
    jingle_lose();
    for (i = 0; i < 40; i++) next_frame();
    if (lives) start_order();
}

static void penalty(const char *why) {
    seconds = seconds > 5u ? seconds - 5u : 1u;
    number2(17, 0, seconds);
    carry = ITEM_NONE;
    sfx_error();
    flash_message(why);
}

static void add_ingredient(void) {
    uint8_t i;
    for (i = 0; i < lv->count; i++) {
        if (added & (1u << i)) continue;
        if (lv->recipe[i] == carry) break;
        if (lv->is_cake) {                  /* conta solo il prossimo */
            penalty("ORDINE ERRATO! -5");
            return;
        }
    }
    if (i == lv->count) {
        penalty("NON SERVE! -5");
        return;
    }
    added |= 1u << i;
    carry = ITEM_NONE;
    sfx_ok();
    if (added == (uint8_t)((1u << lv->count) - 1u)) {
        phase = PH_KNEAD;
        last_side = 0;
        clear_panel();
        draw_progress();
    } else
        draw_recipe();
    msg_timer = 0;
    phase_message();
}

static void start_baking(void) {
    uint8_t i;
    phase = PH_BAKE;
    carry = ITEM_NONE;
    cursor = 0;
    cursor_back = false;
    /* mai nei primi 4 tile: c'e' sempre il tempo di reagire */
    zone_start = 4u + DIV_REG % (uint8_t)(BAR_TILES - 3u - lv->zone);
    clear_panel();
    for (i = 0; i < BAR_TILES; i++)
        put_tile(i, 1, i >= zone_start && i < zone_start + lv->zone
                       ? T_BAR1 : T_BAR0);
    sfx_ok();
    phase_message();
}

static void update_walk(void) {
    uint8_t s;
    walk();
    if ((keys_new & J_B) && phase == PH_GATHER && carry != ITEM_NONE) {
        carry = ITEM_NONE;
        sfx_tick();
        phase_message();
    }
    if (!(keys_new & J_A)) return;
    s = facing_station();
    if (s == ST_NONE) return;
    if (phase == PH_GATHER) {
        if (s < 8u) {
            carry = s;
            sfx_pick();
            flash_message(ingredient_names[s]);
        } else if (s == ST_TABLE && carry != ITEM_NONE)
            add_ingredient();
    } else if (phase == PH_DOUGH && s == ST_OVEN)
        start_baking();
    else if (phase == PH_DELIVER && s == ST_COUNTER) {
        carry = ITEM_NONE;
        order_no++;
        message("CONSEGNATO!");
        draw_sprites();
        jingle_win();
        if (order_no < lv->orders) start_order();
    }
}

static void update_knead(void) {
    bool hit = false;
    if (lv->is_cake) {
        uint8_t side = keys_new & (J_LEFT | J_RIGHT);
        if (side && side != last_side) {
            last_side = side;
            hit = true;
        }
    } else
        hit = (keys_new & J_A) != 0;
    if (!hit) return;
    progress++;
    sfx_knead();
    draw_progress();
    if (progress >= lv->kneads) {
        phase = PH_DOUGH;
        carry = ITEM_IMPASTO;
        sfx_ok();
        draw_recipe();
        phase_message();
    }
}

static void update_bake(void) {
    uint8_t t;
    if (keys_new & J_A) {
        t = (cursor + 4u) >> 3;
        if (t >= zone_start && t < zone_start + lv->zone) {
            phase = PH_DELIVER;
            carry = lv->product;
            sfx_ok();
            clear_panel();
            text(0, 1, "COTTURA PERFETTA");
            phase_message();
        } else
            lose_life(t < zone_start ? "E' CRUDO!" : "BRUCIATO!");
        return;
    }
    if (cursor_back) {
        if (cursor <= lv->speed) cursor_back = false;
        else cursor -= lv->speed;
    } else {
        cursor += lv->speed;
        if (cursor >= (BAR_TILES - 1u) * 8u) cursor_back = true;
    }
}

static void pause_game(void) {
    music_pause();
    message("PAUSA");
    do next_frame(); while (!(keys_new & J_START));
    music_resume();
    phase_message();
}

bool play_level(uint8_t index) {
    lv = &levels[index];
    lives = LIVES;
    order_no = 0;
    player_x = 72;
    player_y = 96;
    dir = DIR_DOWN;
    anim = 0;
    hide_sprites();
    draw_kitchen(index);
    music_play(&song_swing);
    start_order();

    while (lives && order_no < lv->orders) {
        draw_sprites();
        next_frame();
        if (keys_new & J_START) {
            pause_game();
            continue;
        }
        if (++frames == 60u) {
            frames = 0;
            seconds--;
            number2(17, 0, seconds);
            if (seconds && seconds <= 10u) sfx_tick();
            if (!seconds) {
                lose_life("TEMPO SCADUTO!");
                continue;
            }
        }
        if (msg_timer && !--msg_timer) phase_message();
        if (phase == PH_KNEAD) update_knead();
        else if (phase == PH_BAKE) update_bake();
        else update_walk();
    }
    music_stop();
    hide_sprites();
    return lives != 0;
}
