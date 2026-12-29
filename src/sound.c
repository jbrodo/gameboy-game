#include "game.h"

void sound_init(void) {
    NR52_REG = 0x80;
    NR50_REG = 0x77;
    NR51_REG = 0xFF;
    music_init();
}

/* Nota sul canale 2. freq = 2048 - 131072 / Hz */
static void note(uint16_t freq) {
    NR21_REG = 0x80;
    NR22_REG = 0xA2;
    NR23_REG = (uint8_t)freq;
    NR24_REG = 0x80 | (uint8_t)(freq >> 8);
}

static void ch1(uint8_t sweep, uint8_t env, uint16_t freq) {
    NR10_REG = sweep;
    NR11_REG = 0x80;
    NR12_REG = env;
    NR13_REG = (uint8_t)freq;
    NR14_REG = 0x80 | (uint8_t)(freq >> 8);
}

static void wait_frames(uint8_t n) {
    while (n--) next_frame();
}

void sfx_pick(void)  { ch1(0x00, 0x81, 1849); }
void sfx_ok(void)    { ch1(0x15, 0xA2, 1750); }
void sfx_error(void) { ch1(0x1D, 0xC3, 1000); }
void sfx_tick(void)  { ch1(0x00, 0x51, 1923); }

void sfx_knead(void) {              /* canale 4: rumore */
    music_reserve_noise();
    NR41_REG = 0x20;
    NR42_REG = 0x91;
    NR43_REG = 0x63;
    NR44_REG = 0x80;
}

void jingle_win(void) {
    music_pause();                  /* i jingle usano il canale 2 */
    note(1797); wait_frames(8);     /* do */
    note(1849); wait_frames(8);     /* mi */
    note(1881); wait_frames(8);     /* sol */
    note(1923); wait_frames(24);    /* do alto */
    music_resume();
}

void jingle_lose(void) {
    music_pause();
    note(1714); wait_frames(12);
    note(1650); wait_frames(12);
    note(1546); wait_frames(30);
    music_resume();
}
