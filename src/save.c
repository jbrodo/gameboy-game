#include "game.h"

#define SRAM ((volatile uint8_t *)0xA000)

/* Formato: 'P' 'T' livello ~livello. Se non e' valido si parte da 0. */
uint8_t save_load(void) {
    uint8_t level = 0;
    ENABLE_RAM;
    SWITCH_RAM(0);
    if (SRAM[0] == 'P' && SRAM[1] == 'T' && SRAM[2] == (uint8_t)~SRAM[3]
        && SRAM[2] < level_count)
        level = SRAM[2];
    DISABLE_RAM;
    return level;
}

void save_store(uint8_t level) {
    ENABLE_RAM;
    SWITCH_RAM(0);
    SRAM[0] = 'P';
    SRAM[1] = 'T';
    SRAM[2] = level;
    SRAM[3] = (uint8_t)~level;
    DISABLE_RAM;
}
