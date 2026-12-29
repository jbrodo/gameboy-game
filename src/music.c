#include "music.h"

/* Canali: 2 melodia, 3 basso e accordi, 4 spazzole.
   Il canale 1 resta libero per gli effetti. Gira nell'interrupt di vblank,
   quindi il tempo e' regolare anche quando il gioco disegna. */

#define N_HOLD 0u
#define N_OFF  1u
#define N_CHORD 0x80u
#define CHORD_FRAMES 6u

/* Non static: le legge il test automatico. */
uint16_t music_step;
bool music_on = true;

static const song_t *current;
static bool paused;
static uint8_t wait, age, chord, chord_age, noise_busy;
static uint16_t lead_freq;

/* Onda morbida, tra triangolo e contrabbasso */
static const uint8_t waveform[16] = {
    0x02, 0x46, 0x8A, 0xBD, 0xEF, 0xFF, 0xFE, 0xDC,
    0xBA, 0x98, 0x76, 0x54, 0x43, 0x32, 0x21, 0x10
};

static void silence(void) {
    NR22_REG = 0x00;
    NR30_REG = 0x00;
}

static void wave_note(uint16_t f, uint8_t volume) {
    NR30_REG = 0x00;                /* sul DMG va spento prima di ripartire */
    NR30_REG = 0x80;
    NR32_REG = volume;
    NR33_REG = (uint8_t)f;
    NR34_REG = 0x80 | (uint8_t)(f >> 8);
}

static void brush(void) {
    if (noise_busy) return;
    NR41_REG = 0x00;
    NR42_REG = 0x31;
    NR43_REG = 0x11;
    NR44_REG = 0x80;
}

static void play_step(void) {
    const uint8_t *p = current->data + (music_step << 1);
    uint8_t n = *p++;

    if (n == N_OFF) {
        NR22_REG = 0x00;
        lead_freq = 0;
    } else if (n != N_HOLD) {
        lead_freq = note_freq[n - 2u];
        age = 0;
        NR21_REG = 0x80;            /* onda quadra 50%: timbro da clarinetto */
        NR22_REG = 0x96;
        NR23_REG = (uint8_t)lead_freq;
        NR24_REG = 0x80 | (uint8_t)(lead_freq >> 8);
    }

    n = *p;
    if (n & N_CHORD) {
        chord = n & 0x7Fu;
        chord_age = 1;
        wave_note(note_freq[chord_notes[chord][0]], 0x40);
        brush();
    } else if (n > N_OFF) {
        chord_age = 0;
        wave_note(note_freq[n - 2u], 0x20);
    }
    if (++music_step == current->steps) music_step = 0;
}

static void music_tick(void) {
    uint16_t f;
    if (noise_busy) noise_busy--;
    if (!current || paused || !music_on) return;

    if (!wait) {
        play_step();
        wait = current->speed;
    } else {
        /* accordo: tre note in rapida successione, poi stoppato */
        if (chord_age) {
            if (chord_age == CHORD_FRAMES) {
                NR30_REG = 0x00;
                chord_age = 0;
            } else {
                f = note_freq[chord_notes[chord][chord_age >> 1]];
                NR33_REG = (uint8_t)f;
                NR34_REG = (uint8_t)(f >> 8);
                chord_age++;
            }
        }
    }
    wait--;

    /* vibrato sulle note lunghe */
    if (lead_freq) {
        if (age < 16u) age++;
        else {
            age = 16u + ((age + 1u) & 7u);
            f = lead_freq + ((age & 4u) ? 1u : 0u);
            NR23_REG = (uint8_t)f;
            NR24_REG = (uint8_t)(f >> 8);
        }
    }
}

void music_init(void) {
    uint8_t i;
    NR30_REG = 0x00;
    for (i = 0; i < 16; i++) ((volatile uint8_t *)0xFF30)[i] = waveform[i];
    CRITICAL {
        add_VBL(music_tick);
    }
}

void music_play(const song_t *song) {
    CRITICAL {
        if (current != song) {
            silence();
            current = song;
            music_step = 0;
            wait = 0;
            chord_age = 0;
            lead_freq = 0;
        }
        paused = false;
    }
}

void music_stop(void) {
    CRITICAL {
        current = 0;
        silence();
    }
}

void music_pause(void) {
    CRITICAL {
        paused = true;
        silence();
    }
}

void music_resume(void) {
    paused = false;
}

void music_toggle(void) {
    CRITICAL {
        music_on = !music_on;
        silence();
    }
}

void music_reserve_noise(void) {
    noise_busy = 10;
}
