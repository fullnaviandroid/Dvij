/**
 * @file playar.h
 * @brief Проигрыватель нот для STM32 (пример для STM32duino).
 *
 * Класс player проигрывает последовательности нот из массива в PROGMEM.
 * Каждая нота — 3 байта: (note, duration, pause). Специальные значения:
 *   252 — пауза (PAUSE(ps) → 252, 0, ps);
 *   253 — повтор (REPEAT(qu, ag) → 253, qu, ag);
 *   254 — повтор всего (REPEAT_ALL);
 *   255 — конец звука (END_SOUND).
 *
 * Ноты кодируются как 12 * октава + полутон (см. music.h: DO, RE, MI...).
 * Частоты берутся из noteFrequencies[] (PROGMEM).
 *
 * @warning Файл платформозависим: использует multiTone (STM32duino).
 *          На AVR/ESP нужна своя реализация tone().
 *
 * @note Это НЕ часть ядра движка Dvij. Движок не вызывает player
 *       напрямую — только через пользовательский код.
 *
 * @author Anton Novikov (@fullnaviandroid)
 * @date 2026
 * @license MIT
 */

#include "multiTone.h"

// Макрос для чтения частоты ноты из PROGMEM.
// note — индекс в noteFrequencies[] (12 * октава + полутон).
#define GC(note) pgm_read_word(&noteFrequencies[note])

// Таблица частот нот (Гц) для 6 октав.
// Индексация: 12 * октава + полутон, где полутон:
//   0=DO, 1=DO#, 2=RE, 3=RE#, 4=MI, 5=FA, 6=FA#, 7=SOL, 8=SOL#, 9=LYA, 10=LYA#, 11=SI.
// Октавы: 0 — большая, 1 — малая, 2 — первая, 3 — вторая, 4 — третья, 5 — четвёртая.
const uint16_t noteFrequencies[] PROGMEM = {
    65, 69, 73, 78, 82, 87, 92, 98, 104, 110, 116, 123,    // Большая октава
    131, 139, 147, 156, 165, 175, 185, 196, 208, 220, 233, 247,  // Малая октава
    262, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494,  // Первая октава
    523, 554, 587, 622, 659, 698, 740, 784, 831, 880, 932, 988,  // Вторая октава
    1047, 1109, 1175, 1245, 1319, 1397, 1480, 1568, 1661, 1760, 1865, 1976,  // Третья октава
    2093, 2217, 2349, 2489, 2637, 2794, 2960, 3136, 3322, 3520, 3729, 3951   // Четвертая октава
};

// «Пустой» звук: три байта 255 (END_SOUND). Используется как значение
// по умолчанию для канала (init()).
const uint8_t no_Sound[] = {
  255,255,255
};

// Одна нота, прочитанная из массива sound_data.
//  note     — номер ноты (12 * октава + полутон) или спецзначение (252..255);
//  duration — длительность (в единицах bit_interval);
//  pause    — пауза после ноты (в единицах bit_interval).
struct Note_d{
  uint8_t note=0;
  uint8_t duration=0;
  uint8_t pause=0;
};

// Проигрыватель нот. Шаблонный класс.
//  _chenel_count — количество каналов (по умолчанию 2);
//  _bit_interval — базовый интервал в мс (по умолчанию 25). Одна единица
//                  duration/pause = _bit_interval мс.
//
// Канал (Channel) хранит:
//  TTone       — multiTone (генератор тона);
//  multiplier  — множитель интервала (задаётся в setSound());
//  current_note — индекс текущей ноты в sound_data (в нотах, не в байтах);
//  bit_pause   — оставшаяся пауза (в единицах bit_interval);
//  repeat      — счётчик повторов для REPEAT;
//  gap         — пауза между нотами (мс), вычитается из длительности тона;
//  pause       — канал на паузе;
//  mute        — канал замьючен;
//  sound_data  — указатель на массив нот (PROGMEM).
template <uint8_t _chenel_count=2, uint16_t _bit_interval=25>
class player{
  public:
    struct Channel {
        multiTone TTone;
        uint8_t multiplier;
        uint16_t current_note;
        uint16_t bit_pause;
        uint8_t repeat;
        uint8_t gap;
        bool pause=false;
        bool mute=false;
        const uint8_t* sound_data;
    };
    Channel channels[_chenel_count];

    // Инициализирует все каналы: устанавливает no_Sound, сбрасывает
    // multiplier=1, current_note=0, bit_pause=0, repeat=0, gap=5.
    void init(){
      //Serial.println("Test6");
      for(uint8_t c=0; c<_chenel_count; ++c){
        setSound(c, no_Sound, _bit_interval);
        channels[c].multiplier=1;
        channels[c].current_note=0;
        channels[c].bit_pause=0;
        channels[c].repeat=0;
        channels[c].gap=5;
      }
    }

    // Переключает паузу канала. Возвращает новое состояние (true — на паузе).
    bool PausePlay(uint8_t channel){
      channels[channel].pause=!channels[channel].pause;
      return channels[channel].pause;
    }

    // Ставит канал на паузу.
    void Pause(uint8_t channel){
      channels[channel].pause=true;
    }

    // Снимает канал с паузы.
    void Play(uint8_t channel){
      channels[channel].pause=false;
    }

    // Останавливает канал: ставит на паузу и сбрасывает current_note в 0.
    void Stop(uint8_t channel){
      channels[channel].pause=true;
      channels[channel].current_note=0;
    }

    // Переключает mute канала. Возвращает новое состояние (true — замьючен).
    bool Mute(uint8_t channel){
      channels[channel].mute=!channels[channel].mute;
      return channels[channel].mute;
    }

    // Включает звук канала (mute = false).
    void On(uint8_t channel){
      channels[channel].mute=false;
    }

    // Выключает звук канала (mute = true).
    void Off(uint8_t channel){
      channels[channel].mute=true;
    }

    // Обрабатывает один «бит» (вызывается с частотой _bit_interval мс).
    // Для каждого канала:
    //  1. Если канал не на паузе — читает текущую ноту.
    //  2. Если note == 253 (REPEAT) — обрабатывает повтор:
    //     - если pause == repeat — переходит к следующей ноте, сбрасывает repeat;
    //     - иначе — увеличивает repeat и откатывает current_note на duration
    //       (возврат к началу блока).
    //  3. Если note == 255 (END_SOUND) — ничего не делает (звук закончен).
    //  4. Если note == 254 (REPEAT_ALL) — сбрасывает current_note в 0
    //     (повтор с начала).
    //  5. Иначе (обычная нота):
    //     - если bit_pause == 0 — запускает тон (если note < 252 и не mute),
    //       устанавливает bit_pause = pause * multiplier, увеличивает current_note;
    //     - если bit_pause > 0 — уменьшает bit_pause.
    //
    // @note Тон запускается с длительностью
    //       _bit_interval * duration * multiplier - gap (мс).
    //       gap — пауза между нотами, чтобы не сливались.
    //
    // @warning При note == 253 (REPEAT) логика использует поле pause как
    //          счётчик повторов (в REPEAT(qu, ag) → 253, qu, ag, где qu —
    //          количество повторов, ag — на сколько шагов назад).
    void Bit(){
      for(uint8_t c=0; c<_chenel_count; ++c){
        if(!channels[c].pause){
          Note_d note_data=getCurrentNote(c);
          if(note_data.note==253){
            if(note_data.pause==channels[c].repeat){
              channels[c].current_note+=1;
              note_data=getCurrentNote(c);
              channels[c].repeat=0;
            }else{
              channels[c].repeat+=1;
              channels[c].current_note-=note_data.duration;
              note_data=getCurrentNote(c);
            }
          }
          if(note_data.note==255){
            
          }else if(note_data.note==254){
            channels[c].current_note = 0;
          }else{
              
              if(channels[c].bit_pause == 0) {
                  
                  if(note_data.note<252 && !channels[c].mute){
                    uint16_t chist = GC(note_data.note);
                    channels[c].TTone.tone(chist, _bit_interval * (note_data.duration*channels[c].multiplier) - channels[c].gap);
                    //Serial.print(channels[c].current_note);
                    //Serial.print(":");
                    //Serial.print(note_data.note%12);
                    //Serial.print("/");
                    //Serial.println((note_data.note-(note_data.note%12))/12);
                  }
                  channels[c].bit_pause = note_data.pause*channels[c].multiplier;
                  channels[c].current_note+=1;
              }
          }
          if(channels[c].bit_pause > 0){
              channels[c].bit_pause-=1;
          }
        }
      }
    }

    // Устанавливает звук для канала.
    //  channel    — номер канала;
    //  sound_data — указатель на массив нот (PROGMEM);
    //  interval   — интервал в мс (задаёт multiplier = interval / _bit_interval);
    //  _gap       — пауза между нотами (мс), по умолчанию 5.
    //
    // Сбрасывает current_note, bit_pause, repeat; снимает канал с паузы.
    void setSound(uint8_t channel, const uint8_t* sound_data, uint16_t interval, uint8_t _gap=5) {
            //current_sound[channel] = sound_data;

            channels[channel].sound_data=sound_data;
            channels[channel].multiplier=interval/_bit_interval;
            channels[channel].current_note=0;
            channels[channel].bit_pause=0;
            channels[channel].repeat=0;
            channels[channel].gap=_gap;
            Play(channel);

    }
    
    // Читает текущую ноту для канала из sound_data (PROGMEM).
    // Каждая нота — 3 байта: note, duration, pause.
    // Индекс в массиве: current_note * 3.
    Note_d getCurrentNote(uint8_t channel) const {
        Note_d note_data;
        uint16_t index_m=channels[channel].current_note*3;
        note_data.note=pgm_read_byte(&(channels[channel].sound_data[index_m]));
        note_data.duration=pgm_read_byte(&(channels[channel].sound_data[index_m+1]));
        note_data.pause=pgm_read_byte(&(channels[channel].sound_data[index_m+2]));
        return note_data;
    }
};