/**
 * @file sound.h
 * @brief Короткие звуки для проигрывателя (пример).
 *
 * Формат данных — тот же, что в music.h: каждая нота — 3 байта
 * (note, duration, pause), специальные значения 252..255.
 *
 *
 * @author Anton Novikov (@fullnaviandroid)
 * @date 2026
 * @license MIT
 */


// =============================================
// Прыжок
// =============================================
const uint8_t testJ[] PROGMEM = {
    NOTE(2, SI_b,  2, 0),
    NOTE(3, SOL,  1, 0),
    END_SOUND
};


// =============================================
// Звук низкого заряда батареи
// =============================================
const uint8_t sound_low_battary[] PROGMEM = {
    PAUSE(8),
    NOTE(8, MI, 1, 0), 
    REPEAT_ALL
};

// =============================================
// СМЕРТЬ
// =============================================
const uint8_t deathSound[] PROGMEM = {
    PAUSE(1),

    NOTE(3, DO,  1, 0),
    NOTE(2, SI,  1, 0),
    NOTE(3, DO,  2, 6),

    NOTE(2, SI,  4, 1),
    NOTE(3, FA,  3, 4), 

    NOTE(3, FA,  4, 1), 
    NOTE(3, FA,  5, 0), 
    NOTE(3, MI,  5, 0),
    NOTE(3, RE,  5, 0),

    NOTE(3, DO,  4, 4),
    NOTE(2, SOL,  4, 4),

    NOTE(1, DO,  8, 0),
    END_SOUND
};

