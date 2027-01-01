/**
 * @file timerMsec.h
 * @brief Простой таймер на millis() для движка Dvij.
 *
 * Класс timerMsec реализует неблокирующий таймер с периодом в миллисекундах.
 * Используется в Dvij для ограничения частоты кадров (1000/_FRAME мс).
 *
 * Схема работы:
 *   tm.set(period);           // задать период
 *   в цикле:
 *     tm.tick();              // обновить состояние
 *     if (tm.isRun()) { ... } // один раз за период
 *
 * @author Anton Novikov (@fullnaviandroid)
 * @date 2026
 * @license MIT
 */
#pragma once

// Неблокирующий таймер с периодом в миллисекундах.
//
// Поля:
//  previousMillis — время предыдущего срабатывания (millis());
//  currentMillis  — время последнего вызова tick()/isRun();
//  interval       — период в миллисекундах;
//  Run            — флаг «пора срабатывать». Устанавливается в tick(),
//                   сбрасывается в isRun().
class timerMsec{
  public:
    uint32_t previousMillis;
    uint32_t currentMillis;
    uint16_t interval;
    bool Run=false;

    // Задаёт период таймера (мс) и запоминает текущее время как предыдущее.
    // После вызова таймер начнёт отсчёт заново.
    void set(long ms){
      interval=ms;
      previousMillis = millis();
    };

    // Обновляет состояние таймера. Вызывается в каждом цикле.
    // Если с previousMillis прошло >= interval — устанавливает Run = true
    // и сдвигает previousMillis на текущее время.
    void tick(){
      currentMillis = millis();
      if (currentMillis - previousMillis >= interval) {
        previousMillis = currentMillis;
        Run=true;
      }
    };

    // Возвращает true, если таймер сработал с прошлого вызова, и сбрасывает
    // флаг Run. Вызывается один раз за цикл (после tick()).
    bool isRun(){
      currentMillis = millis();
      bool runVR = Run;
      Run=false;
      return runVR;
    };
};