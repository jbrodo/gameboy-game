#ifndef MUSIC_H
#define MUSIC_H

#include <gb/gb.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    const uint8_t *data;            /* coppie melodia, accompagnamento */
    uint16_t steps;
    uint8_t speed;                  /* fotogrammi per passo */
} song_t;

extern const uint16_t note_freq[];
extern const uint8_t chord_notes[][3];
extern const song_t song_waltz, song_swing;

void music_init(void);
void music_play(const song_t *song);    /* non riparte se sta gia' suonando */
void music_stop(void);
void music_pause(void);
void music_resume(void);
void music_toggle(void);                /* accesa/spenta dal giocatore */
void music_reserve_noise(void);         /* lascia il canale 4 agli effetti */

#endif
