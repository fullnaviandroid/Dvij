/**
 * @file multiTone.h
 * @brief Генератор тона на аппаратном таймере STM32 (пример для STM32duino).
 *
 * Класс multiTone генерирует прямоугольный сигнал заданной частоты на двух
 * пинах (pin и pinG — «горячий» и «земляной»/комплементарный) с помощью
 * HardwareTimer. Используется как «низкий уровень» для playar.h.
 *
 * @warning Файл платформозависим: использует STM32duino-специфичные функции
 *          (HardwareTimer, PinName, STM_PORT, STM_LL_GPIO_PIN, digital_io_*).
 *          На AVR/ESP не соберётся. Для других платформ нужна своя реализация
 *          tone() (например, на AVR — встроенная tone()).
 *
 * @note Это НЕ часть ядра движка Dvij. Движок не вызывает multiTone
 *       напрямую — только через пользовательский код (playar.h).
 *
 * @author Anton Novikov (@fullnaviandroid)
 * @date 2026
 * @license MIT
 */

// Максимальная частота, которую принимает tone(). Выше — игнорируется.
#define MAX_FREQ  65535

// Генератор тона на аппаратном таймере STM32.
//
// Поля:
//  pin   — «горячий» пин (PinName);
//  pinG  — комплементарный пин (PinName). Тоглится вместе с pin — это
//          позволяет подключить динамик/пьезо по мостовой схеме (удвоение
//          амплитуды);
//  count — счётчик переключений. Если > 0 — уменьшается на каждом тике;
//          если < 0 — переключения бесконечны; если 0 — сигнал выключен;
//  TT    — указатель на HardwareTimer (создаётся в init()).
class multiTone{
  private:
    PinName pin=NC;
    PinName pinG=NC;
    int32_t count=0;
    HardwareTimer *TT=NULL;
  public:
  
  // Колбэк, вызываемый таймером на каждом тике.
  // Тоглит pin и pinG, пока count != 0. Когда count == 0 — устанавливает
  // оба пина в 0 (сигнал выключен).
  //
  // @note Если count < 0 (бесконечный тон), уменьшение не происходит —
  //       сигнал продолжается до явного вызова tone(0) или pause().
  void tonePeriodElapsedCallback(){
    GPIO_TypeDef *port = get_GPIO_Port(STM_PORT(pin));
    GPIO_TypeDef *portG = get_GPIO_Port(STM_PORT(pinG));

    if (port != NULL) {
      if (count != 0) {
        if (count > 0) {
          count--;
        }
        digital_io_toggle(port, STM_LL_GPIO_PIN(pin));
        digital_io_toggle(portG, STM_LL_GPIO_PIN(pinG));
      } else {
        digital_io_write(port, STM_LL_GPIO_PIN(pin), 0);
        digital_io_write(portG, STM_LL_GPIO_PIN(pinG), 0);
      }
    }
  }

  // Инициализирует пины и таймер.
  //  _pin    — «горячий» пин (номер Arduino);
  //  _pinG   — комплементарный пин;
  //  HTimer  — аппаратный таймер (например, TIM1, TIM2).
  //
  // Настраивает пины как OUTPUT_PP (push-pull), устанавливает в 0.
  // Создаёт HardwareTimer, если ещё не создан.
  void init(uint8_t _pin, uint8_t _pinG, TIM_TypeDef *HTimer)
  {
    pin = digitalPinToPinName(_pin);
    pinG = digitalPinToPinName(_pinG);

    GPIO_TypeDef *port = get_GPIO_Port(STM_PORT(pin));
    GPIO_TypeDef *portG = get_GPIO_Port(STM_PORT(pinG));

    if (TT == NULL) {
      //Serial.println("Test3");
      TT = new HardwareTimer(HTimer);
    }

    pin_function(pin, STM_PIN_DATA(STM_MODE_OUTPUT_PP, GPIO_NOPULL, 0));
    pin_function(pinG, STM_PIN_DATA(STM_MODE_OUTPUT_PP, GPIO_NOPULL, 0));
    digital_io_write(port, STM_LL_GPIO_PIN(pin), 0);
    digital_io_write(portG, STM_LL_GPIO_PIN(pinG), 0);
  }

  // Запускает тон заданной частоты и длительности.
  //  frequency — частота (Гц). 0 — выключить;
  //  duration  — длительность (мс). 0 — бесконечно.
  //
  // @note timFreq = 2 * frequency — таймер генерирует переключения вдвое
  //       чаще, чем частота тона (каждый период — два переключения).
  //
  // @note count = (timFreq * duration) / 1000 — количество переключений
  //       за duration мс. Если duration == 0 — count = -1 (бесконечно).
  //
  // @warning При frequency > MAX_FREQ тон игнорируется (не запускается).
  void tone(unsigned int frequency, unsigned long duration)
  {

    uint32_t timFreq = 2 * frequency;
    if (TT != NULL) {
        TT->pause();
    }
    if (frequency <= MAX_FREQ) {
      if (frequency == 0) {
        if (TT != NULL) {
            TT->pause();
        }
      } else {
        //Calculate the toggle count
        if (duration > 0) {
          count = ((timFreq * duration) / 1000);
        } else {
          count = -1;
        }

        GPIO_TypeDef *portG = get_GPIO_Port(STM_PORT(pinG));
        digital_io_write(portG, STM_LL_GPIO_PIN(pinG), 1);

        TT->setOverflow(timFreq, HERTZ_FORMAT);
        TT->attachInterrupt([this]() { 
          this->tonePeriodElapsedCallback(); 
        });
        TT->resume();
      }
    }
  }
};

