/**
 * @file battery.h
 * @brief Измерение напряжения АКБ через резистивный делитель (STM32F103).
 *
 * Класс BatteryMonitor измеряет напряжение батареи через резистивный делитель,
 * используя внутренний источник опорного напряжения (VREFINT) для компенсации
 * нестабильности питания МК. Это позволяет получать стабильные показания даже
 * при просадках VDDA (например, при питании от той же батареи).
 *
 * Схема подключения:
 *   BAT+ --- R1 ---+--- R2 --- GND
 *                  |
 *                  +--- ADC (pin)
 *
 *   pinZ — пин контроля зарядки (HIGH — идёт зарядка, напряжение считается
 *          максимальным, возвращается 5000 мВ).
 *
 * @warning Файл платформозависим: использует STM32duino-специфичные функции
 *          (AVREF, VREFINT_CAL_ADDR, analogReadResolution, INPUT_ANALOG).
 *          На AVR/ESP не соберётся. Для других платформ нужна своя реализация.
 *
 * @note Это НЕ часть ядра движка Dvij. Движок не вызывает BatteryMonitor
 *       напрямую — только через пользовательский код.
 *
 * @author Anton Novikov (@fullnaviandroid)
 * @date 2026
 * @license MIT
 */

#include "stm32f1xx_hal_adc.h"
// Измеряет напряжение АКБ через резистивный делитель с использованием VREFINT.
//
// Поля:
//  _adcPin      — аналоговый пин делителя;
//  _zhdPin      — пин контроля зарядки (HIGH — зарядка идёт);
//  _dividerRatio — коэффициент делителя (R1+R2)/R2;
//  VREFINT_CAL_ADDR — адрес заводского калибровочного значения VREFINT
//                     в памяти STM32F103 (0x1FFFF7BA);
//  VDDA_TYPICAL — типовое напряжение питания (3.3 В) — используется как
//                 запасное, если VREFINT недоступен;
//  _vrefintCal  — калибровочное значение VREFINT (из памяти или вручную);
//  _samples     — количество усреднений АЦП.
class BatteryMonitor {
public:
    // Конфигурация
    uint8_t _adcPin;           // Пин подключения делителя
    uint8_t _zhdPin;           // Пин подключенной зардки
    float _dividerRatio;       // Коэффициент делителя (R1+R2)/R2
    
    // Калибровочные данные STM32F103
    static const uint16_t VREFINT_CAL_ADDR = 0x1FFFF7BA;
    static constexpr float VDDA_TYPICAL = 3.3f;      // Типовое напряжение питания
    
    // Внутренние переменные
    uint16_t _vrefintCal;      // Калибровочное значение VREFINT
    uint8_t _samples;          // Количество усреднений
    
    /**
     * Чтение сырого значения АЦП с усреднением
     */
    uint32_t readADC_Avg(uint8_t pin, uint8_t samples) {
        uint32_t sum = 0;
        for (uint8_t i = 0; i < samples; i++) {
            sum += analogRead(pin);
        }
        return sum / samples;
    }
    
    /**
     * Измерение реального напряжения питания МК (VDDA)
     * с использованием внутреннего источника VREFINT
     */
    float measureRealVDDA() {
        // Чтение канала VREFINT (канал 17 на STM32F103)
        uint32_t vrefint_raw = readADC_Avg(AVREF, _samples);
        
        if (vrefint_raw == 0 || _vrefintCal == 0) {
            return VDDA_TYPICAL; // Защита от деления на 0
        }
        
        // Вычисление реального VDDA: VDDA = 3.3V * (VREFINT_CAL / VREFINT_DATA)
        float vdda = (1.20f * 4095.0f) / ((float)vrefint_raw);
        
        // Ограничение разумными пределами
        return constrain(vdda, 2.0f, 3.6f);
    }
    
    /**
     * Конструктор
     * @param pin Аналоговый пин подключения делителя
     * @param resistorRatio Коэффициент делителя: (R1+R2)/R2. По умолчанию 2.0 (100к+100к)
     * @param samples Количество усреднений АЦП. По умолчанию 8
     */
    BatteryMonitor(uint8_t pin, uint8_t pinZ, 
                   float resistorRatio = 2.0f, uint8_t samples = 8) 
        : _adcPin(pin), _zhdPin(pinZ),
          _dividerRatio(resistorRatio), _samples(samples) {
        
        // Чтение заводского калибровочного значения VREFINT
        _vrefintCal = 0x5D1;//*(uint16_t*)VREFINT_CAL_ADDR;
        
        // Настройка АЦП
        analogReadResolution(12);
        pinMode(_adcPin, INPUT_ANALOG);
        pinMode(_zhdPin, INPUT);
    }
    
    
    /**
     * Получить текущее напряжение АКБ
     * @return Напряжение в милливольтах (мВ)
     */
    uint16_t getVoltageMV() {
        // 1. Измеряем реальное напряжение питания МК
        float realVDDA = measureRealVDDA();
        
        // 2. Измеряем напряжение на делителе
        if(digitalRead(_zhdPin) == HIGH){
            return 5000;
        }

        uint32_t vbat_raw = readADC_Avg(_adcPin, _samples);
        
        // 3. Преобразуем в напряжение на пине (Вольты)
        float voltage_pin = (vbat_raw / 4095.0f) * realVDDA;
        
        // 4. Умножаем на коэффициент делителя и конвертируем в мВ
        uint16_t voltage_mv = (uint16_t)(voltage_pin * _dividerRatio * 1000);
        
        return voltage_mv;
    }
    
    
};