/**
 * @file base.h
 * @brief Базовые макросы и платформозависимые утилиты движка Dvij.
 *
 * Содержит:
 *  - битовые макросы getBitData/setBitData для упакованных полей;
 *  - математические макросы sign/abs;
 *  - макросы для приведения массивов к структурам;
 *  - заглушки min/max для платформ, где их нет;
 *  - конфигурацию тактирования для STM32 BluePill (F103C8).
 *
 * @author Anton Novikov (@fullnaviandroid)
 * @date 2026
 * @license MIT
 */
#pragma once

// Извлекает поле из упакованного байта/слова.
//  storage — упакованное значение (uint8_t/uint16_t);
//  shift   — смещение поля (младший бит поля);
//  size    — количество бит в поле (1..7).
// Возвращает значение поля (без знака).
//
// Пример: getBitData(render_data, 5, 3) — извлечь 3 бита, начиная с бита 5
#define getBitData(storage, shift, size) ((storage & (~(B11111110<<size)) << shift) >> shift)

// Устанавливает поле в упакованном значении.
//  storage — упакованное значение (изменяется на месте);
//  val     — новое значение поля;
//  shift   — смещение поля;
//  size    — количество бит в поле (1..7).
// Остальные биты storage сохраняются.
#define setBitData(storage, val, shift, size) storage=((storage & (~((~(B11111110<<size)) << shift))) | ((val & (~(B11111110<<size))) << shift))

// Знак числа: -1 для отрицательных, 0 для нуля, 1 для положительных.
// Работает для целых и дробных типов.
#define sign(x) ((x > 0) - (x < 0))

// Модуль числа. Для отрицательных возвращает -x, для остальных — x.
#define abs(x) (x < 0 ? -x : x)

// Приводит массив к указателю на структуру.
//  type  — тип структуры;
//  array — массив (например, uint8_t[] из PROGMEM);
//  var   — имя новой переменной-указателя.
// Пример: arrayToStruct(SpriteData, sprites_raw, sprites); → SpriteData* sprites = (SpriteData*)sprites_raw;
#define arrayToStruct(type, array, var) type* var=(type*)array

// Приводит указатель на данные к указателю на структуру.
//  type — тип структуры;
//  data — указатель на данные (void* или uint8_t*).
// Пример: getDataObj(ObjectTypeData, ptr) → (ObjectTypeData*)ptr;
#define getDataObj(type, data) ((type*)data)

// На STM32duino и ESP32 стандартные min/max могут отсутствовать или
// конфликтовать с системными. Определяем свои для этих платформ.
// На AVR (Arduino Uno/Nano) min/max уже есть в Arduino.h — не трогаем.
#if defined(ARDUINO_BLUEPILL_F103C8) or defined(ESP32)
    #define min(a, b) ((a) < (b) ? (a) : (b))
    #define max(a, b) ((a) > (b) ? (a) : (b))
#endif

// Конфигурация тактирования для STM32F103C8 (BluePill).
// Вызывается из setup() пользовательского скетча (см. пример).
//
// Настройки:
//  - HSE (внешний кварц) включён;
//  - PLL от HSE с множителем 9 → 72 МГц (при кварце 8 МГц);
//  - SYSCLK = PLL;
//  - AHB = SYSCLK / 4 = 18 МГц;
//  - APB1 = HCLK / 2 = 9 МГц;
//  - APB2 = HCLK / 1 = 18 МГц;
//  - Flash latency = 2 wait state.
#if defined(ARDUINO_BLUEPILL_F103C8)
WEAK void SystemClock_Config_m(void)
    {
    RCC_OscInitTypeDef RCC_OscInitStruct = {};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {};
    RCC_PeriphCLKInitTypeDef PeriphClkInit = {};

    /** Initializes the RCC Oscillators according to the specified parameters
    * in the RCC_OscInitTypeDef structure.
    */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    /** Initializes the CPU, AHB and APB buses clocks
    */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                                |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV4;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
    {
        Error_Handler();
    }

    //ADC1->CR2 |= ADC_CR2_TSVREFE;

    }
#endif