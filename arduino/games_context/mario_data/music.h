/**
 * @file music.h
 * @brief Ноты и музыкальные последовательности для проигрывателя (пример).
 *
 * Формат данных:
 *  - Нота кодируется как 12 * октава + полутон. Полутон:
 *      0=DO, 1=DO#, 2=RE, 3=RE#, 4=MI, 5=FA, 6=FA#, 7=SOL, 8=SOL#, 9=LYA, 10=LYA#, 11=SI.
 *    Октавы: 0 — большая, 1 — малая, 2 — первая, 3 — вторая, 4 — третья, 5 — четвёртая.
 *  - Каждая нота — 3 байта: (note, duration, pause). duration и pause — в
 *    единицах базового интервала (см. player::_bit_interval).
 *  - Специальные значения:
 *      252 — пауза (PAUSE(ps) → 252, 0, ps);
 *      253 — повтор (REPEAT(qu, ag) → 253, qu, ag);
 *      254 — повтор всего (REPEAT_ALL);
 *      255 — конец звука (END_SOUND).
 *
 *
 * @author Anton Novikov (@fullnaviandroid)
 * @date 2026
 * @license MIT
 */

// Ноты одной октавы (полутона). 12 * октава + полутон — индекс в
// noteFrequencies[] (см. playar.h).
#define DO 0
#define DO_d 1
#define RE_b 1
#define RE 2
#define RE_d 3
#define MI_b 3
#define MI 4
#define FA 5
#define FA_d 6
#define SOL_b 6
#define SOL 7
#define SOL_d 8
#define LYA_b 8
#define LYA 9
#define LYA_d 10
#define SI_b 10
#define SI 11

// Нота: 3 байта (note, duration, pause).
//  act  — октава (0..5);
//  note — полутон (DO..SI);
//  dl   — длительность (в единицах bit_interval);
//  ps   — пауза после ноты (в единицах bit_interval).
// Пример: NOTE(3, MI, 1, 0) → 3*12+4, 1, 1.
#define NOTE(act, note, dl, ps) 12*act+note, dl, dl+ps

// Пауза: 3 байта (252, 0, ps).
#define PAUSE(ps) 252, 0, ps

// Повтор фрагмента: 3 байта (253, qu, ag).
//  qu — количество повторов;
//  ag — на сколько шагов назад (в нотах) вернуться.
#define REPEAT(qu, ag) 253, qu, ag

// Повтор всего звука с начала: 2 байта (254, 0) — но в макросах передаётся
// как одно значение, следующие два байта не используются.
#define REPEAT_ALL 254

// Конец звука: 2 байта (255, 0) — аналогично.
#define END_SOUND 255


// Основная тема (пример). Формат — массив байт в PROGMEM.
// Содержит ноты, паузы, повторы и REPEAT_ALL в конце.
const uint8_t marioTheme[] PROGMEM = {
    PAUSE(8),

    NOTE(3, MI, 1, 0),   
    NOTE(3, MI, 1, 1),   
    NOTE(3, MI, 1, 1),   
    NOTE(3, DO, 1, 0),   
    NOTE(3, MI, 2, 0),   

    NOTE(3, SOL, 2, 2),  
    NOTE(2, SOL, 2, 2),   

    NOTE(3, DO, 2, 1),
    NOTE(2, SOL, 2, 1),
    NOTE(2, MI, 2, 1),

    NOTE(2, LYA, 2, 0),
    NOTE(2, SI, 2, 0),
    NOTE(2, SI_b, 1, 0),
    NOTE(2, LYA, 2, 1),

    NOTE(2, SOL, 1, 0),
    NOTE(3, MI, 1, 0),
    NOTE(3, SOL, 1, 0),
    NOTE(3, LYA, 2, 0),
    NOTE(3, FA, 1, 0),
    NOTE(3, SOL, 1, 1),

    NOTE(3, MI, 2, 0),
    NOTE(3, DO, 1, 0),
    NOTE(3, RE, 1, 0),
    NOTE(2, SI, 2, 1),

    REPEAT(17, 1),
    
    NOTE(1, DO, 2, 0),
    NOTE(3, SOL, 1, 0),
    NOTE(3, FA_d, 1, 0),
    NOTE(3, FA, 1, 0),
    NOTE(3, RE_d, 2, 0),
    NOTE(3, MI, 1, 1),

    NOTE(2, SOL_d, 1, 0),
    NOTE(2, LYA, 1, 0),
    NOTE(3, DO, 1, 1),
    NOTE(2, LYA, 1, 0),
    NOTE(3, DO, 1, 0),
    NOTE(3, RE, 1, 0),

    NOTE(1, DO, 2, 0),
    NOTE(3, SOL, 1, 0),
    NOTE(3, FA_d, 1, 0),
    NOTE(3, FA, 1, 0),
    NOTE(3, RE_d, 2, 0),
    NOTE(3, MI, 1, 1),

    NOTE(4, DO, 2, 0),
    NOTE(4, DO, 1, 0),
    NOTE(4, DO, 2, 0),
    NOTE(1, SOL, 2, 0),

    NOTE(1, DO, 2, 0),
    NOTE(3, SOL, 1, 0),
    NOTE(3, FA_d, 1, 0),
    NOTE(3, FA, 1, 0),
    NOTE(3, RE_d, 2, 0),
    NOTE(3, MI, 1, 1),

    NOTE(2, SOL_d, 1, 0),
    NOTE(2, LYA, 1, 0),
    NOTE(3, DO, 1, 1),
    NOTE(2, LYA, 1, 0),
    NOTE(3, DO, 1, 0),
    NOTE(3, RE, 1, 0),

    NOTE(1, DO, 2, 0),
    NOTE(3, MI_b, 2, 1),
    NOTE(3, RE, 2, 1),

    NOTE(3, DO, 2, 1),
    NOTE(1, SOL, 1, 0),
    NOTE(1, SOL, 2, 0),
    NOTE(1, DO, 2, 0),

    REPEAT(41, 1),

    NOTE(3, DO, 1, 0),
    NOTE(3, DO, 1, 1),
    NOTE(3, DO, 1, 1),
    NOTE(3, DO, 1, 0),
    NOTE(3, RE, 2, 0),

    NOTE(3, MI, 1, 0),
    NOTE(3, DO, 1, 1),
    NOTE(2, LYA, 1, 0),
    NOTE(2, SOL, 4, 0),

    NOTE(3, DO, 1, 0),
    NOTE(3, DO, 1, 1),
    NOTE(3, DO, 1, 1),
    NOTE(3, DO, 1, 0),
    NOTE(3, RE, 1, 0),
    NOTE(3, MI, 1, 0),

    NOTE(1, SOL, 2, 1),
    NOTE(1, DO, 1, 2),
    NOTE(0, SOL, 2, 0),

    NOTE(3, DO, 1, 0),
    NOTE(3, DO, 1, 1),
    NOTE(3, DO, 1, 1),
    NOTE(3, DO, 1, 0),
    NOTE(3, RE, 2, 0),

    NOTE(3, MI, 1, 0),
    NOTE(3, DO, 1, 1),
    NOTE(2, LYA, 1, 0),
    NOTE(2, SOL, 4, 0),

    NOTE(3, MI, 1, 0),
    NOTE(3, MI, 1, 1),
    NOTE(3, MI, 1, 1),
    NOTE(3, DO, 1, 0),
    NOTE(3, MI, 2, 0),

    NOTE(3, SOL, 2, 2),
    NOTE(1, SOL, 2, 2),

    NOTE(3, DO, 2, 1),
    NOTE(2, SOL, 2, 1),
    NOTE(2, MI, 2, 1),

    NOTE(2, LYA, 2, 0),
    NOTE(2, SI, 2, 0),
    NOTE(2, SI_b, 1, 0),
    NOTE(2, LYA, 2, 1),

    NOTE(2, SOL, 1, 0),
    NOTE(3, MI, 1, 0),
    NOTE(3, SOL, 1, 0),
    NOTE(3, LYA, 2, 0),
    NOTE(3, FA, 1, 0),
    NOTE(3, SOL, 1, 1),

    NOTE(3, MI, 2, 0),
    NOTE(3, DO, 1, 0),
    NOTE(3, RE, 1, 0),
    NOTE(2, SI, 2, 1),

    REPEAT(17, 1),

    PAUSE(8),

    REPEAT_ALL
};
