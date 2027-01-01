# Dvij — 2D-движок для монохромных OLED-дисплеев

Dvij (от рус. «движ») — лёгкий 2D-движок для монохромных OLED-дисплеев
(SSD1306 и подобных) на Arduino-совместимых платформах (AVR, STM32, ESP32).
Движок даёт тайловую карту со скроллингом, спрайты с анимацией и
прозрачностью, коллизии, простую физику, меню и встроенный шрифт 3×5.

В репозитории — сам движок, пример игры в стиле Mario, редакторы спрайтов и
карт, а также печатная плата для мини-приставки.

> Статус: движок стабилен, примеры работают. Редакторы спрайтов и карт —
> сырые (написаны наспех с помощью нейросети и потом дошлифованы вручную).
> Печатная плата — последняя версия модифицирована (см. ниже).

## Возможности

- Тайловая карта с горизонтальным или вертикальным скроллингом.
- Спрайты: анимация (до 4 кадров), прозрачность, поворот 90°/180°/270°,
  отражение по X/Y, повтор (repeat_x / repeat_y).
- Коллизии: объект–карта, объект–объект, объект–статичный объект, зоны
  (area) для триггеров.
- Физика: ускорение (usk), трение (trm), скорость (sk).
- Меню с навигацией и обработкой кнопок (через GyverButton).
- Встроенный шрифт 3×5 (A–Z, 0–9, >, =, *, -) и цифры.
- Шаблонный класс: тип дисплея, размер экрана, разрешение тайла,
  количество объектов и т.д. задаются при наследовании.
- PROGMEM: спрайты и карты хранятся во Flash, не занимая SRAM.

## Быстрый старт

1. Установите Arduino IDE (или PlatformIO).
2. Установите библиотеку GyverButton (менеджер библиотек Arduino).
3. Откройте arduino/GAME.ino.
4. Выберите плату: STM32 BluePill F103C8 (STM32duino) — пример настроен
   под неё. Для AVR/ESP32 потребуется адаптация пинов и звука
   (см. #if defined(...) в mario.h).
5. Установите зависимости: STM32duino, Wire (microWire для AVR).
6. Загрузите скетч.
7. Подключите дисплей SSD1306 (I2C), кнопки и (опционально) динамик —
   см. распиновку в mario.h (PIN_BUTTON_*) и initGame().

Пример рассчитан на STM32 BluePill F103C8. Для других платформ
потребуется адаптация: пины кнопок, таймеры, звук (playar.h/multiTone.h —
примеры для STM32), батарея (battery.h — STM32).

## Пример игры

mario.h — пример использования движка: GameClass наследует
Dvij<MiniSSD1306, 128, 64, ...> и реализует виртуальные методы initGame,
ButtonPress/ButtonRelease, Collision_map/obj/stat, pre_sm/pre_cl/pre_rs,
pos_rs/pos_rs_all/pos_rs_el_menu.

Пример демонстрирует карту 80×6 (RLE) и 8×6 (без сжатия), спрайты с
анимацией, врагов, панцири, смерть, прыжки, меню (START, POWER SAVING,
SOUND, MUSIC), паузу, индикатор батареи, музыку и звуки.

## Виртуальные методы движка

`Dvij` — абстрактный класс: он реализует общую логику (карта, спрайты,
коллизии, рендер), но оставляет игру на откуп наследнику через чисто
виртуальные методы. Наследник (например, `GameClass` в `mario.h`) должен
переопределить **все** методы ниже — иначе класс не скомпилируется.

### Инициализация

```cpp
void initGame();
void initObjectG(_TYPE_OBJECT_G new_object, uint8_t IdObject);
void initObjectS(_TYPE_OBJECT_S new_object, uint8_t IdObject);
int8_t setPinButton(uint8_t indexButton);
void ButtonPress(uint8_t indexButton);
void ButtonRelease(uint8_t indexButton);
```

- `initGame()` — вызывается из `Dvij::init()` после инициализации дисплея и
  кнопок. Здесь настраиваются звук, таймеры, меню, спрайты.
- `initObjectG(new_object, IdObject)` — вызывается при создании динамического
  объекта из карты (`new_object_map()`). Наследник может настроить объект
  (скорость, направление) и вставить его через `insert_object_G()`.
- `initObjectS(new_object, IdObject)` — то же для статичного объекта.
- `setPinButton(indexButton)` — возвращает номер пина для кнопки. Используется
  в `initButtons()`.
- `ButtonPress(indexButton)` / `ButtonRelease(indexButton)` — вызываются при
  нажатии/отпускании кнопки.

### Движение (smesh)

```cpp
void pre_sm();
void pre_sm_obj(_TYPE_OBJECT_G* Object,
                int8_t* rs_usk_x, int8_t* rs_usk_y,
                int8_t* rs_trm_x, int8_t* rs_trm_y);
void pos_sm_obj(_TYPE_OBJECT_G* Object);
```

- `pre_sm()` — один раз до движения всех объектов.
- `pre_sm_obj(Object, &usk_x, &usk_y, &trm_x, &trm_y)` — для каждого объекта
  перед расчётом движения. Можно изменить ускорение и трение (по указателю).
- `pos_sm_obj(Object)` — после расчёта движения объекта.

### Коллизии

```cpp
void pre_cl();
void pre_cl_obj(_TYPE_OBJECT_G* Object);
void Collision_map(_TYPE_OBJECT_G* ObjectM, uint8_t type,
                   uint8_t side, uint8_t depth, bool repeat = false);
void Collision_obj(_TYPE_OBJECT_G* ObjectM, _TYPE_OBJECT_G* ObjectS,
                   uint8_t side, uint8_t depth, bool repeat = false);
void Collision_stat(_TYPE_OBJECT_G* ObjectM, _TYPE_OBJECT_S* ObjectS,
                    uint8_t side, uint8_t depth, bool repeat = false);
void Collision_area_obj(uint8_t area_type, uint16_t area_data,
                        _TYPE_OBJECT_G* ObjectS, uint8_t side, uint8_t depth,
                        int16_t area_x, int16_t area_y,
                        uint8_t area_width, uint8_t area_height);
void Collision_area_stat(uint8_t area_type, uint16_t area_data,
                         _TYPE_OBJECT_S* ObjectS, uint8_t side, uint8_t depth,
                         int16_t area_x, int16_t area_y,
                         uint8_t area_width, uint8_t area_height);
void pos_cl_obj(_TYPE_OBJECT_G* Object);
```

- `pre_cl()` — один раз до всех коллизий.
- `pre_cl_obj(Object)` — перед проверкой коллизий для объекта.
- `Collision_map(Object, type, side, depth, repeat)` — столкновение с тайлом
  карты. `type` — логический тип тайла, `side` — сторона (`COLLISION_*`),
  `depth` — глубина проникновения.
- `Collision_obj(ObjectM, ObjectS, side, depth, repeat)` — столкновение двух
  динамических объектов. Вызывается дважды: для `ObjectM` со стороной `side`
  и для `ObjectS` с противоположной (`side ^ 1`).
- `Collision_stat(ObjectM, ObjectS, side, depth, repeat)` — столкновение
  динамического объекта со статичным.
- `Collision_area_obj` / `Collision_area_stat` — столкновение с «зоной» (area),
  созданной через `getCollArea()`.
- `pos_cl_obj(Object)` — после проверки коллизий для объекта.

### Рендер

```cpp
void pre_rs();
void pre_rs_obj(_TYPE_OBJECT_G* Object, bool* hidden);
void pos_rs_obj(_TYPE_OBJECT_G* Object);
void pre_rs_obj_stat(_TYPE_OBJECT_S* Object, bool* hidden);
void pos_rs_obj_stat(_TYPE_OBJECT_S* Object);
void pos_rs(uint8_t layer = 0);
void pos_rs_menu();
void pos_rs_all();
void pos_rs_el_menu(uint8_t id_el, uint8_t x_el, uint8_t y_el, uint8_t len_el);
```

- `pre_rs()` — один раз до рендера всех слоёв.
- `pre_rs_obj(Object, &hidden)` — перед рендером объекта. Можно скрыть объект
  (`*hidden = true`).
- `pos_rs_obj(Object)` — после рендера объекта.
- `pre_rs_obj_stat` / `pos_rs_obj_stat` — то же для статичных объектов.
- `pos_rs(layer)` — после рендера слоя (пользовательский рендер).
- `pos_rs_menu()` — после рендера меню.
- `pos_rs_all()` — после всего рендера (последний хук перед `update()`).
- `pos_rs_el_menu(id_el, x_el, y_el, len_el)` — для дополнительных элементов
  меню (например, «ON/OFF» рядом с пунктом).

### Порядок вызовов за кадр

```
ani_sm → pre_sm → smesh → pre_cl → getCollMap ×2 → getCollObj
→ load_object → pre_rs → clear → rs_global+pos_rs (по слоям)
→ rs_menu+pos_rs_menu (если rejim_render <= 2) → pos_rs_all → update
```

### Минимальный наследник

Достаточно переопределить все методы (пустые тела — ок), например:

```cpp
class MyGame : public Dvij<MyDisplay, 128, 64> {
public:
    void initGame() override {}
    void initObjectG(GameObject o, uint8_t id) override { insert_object_G(o); }
    void initObjectS(GameObjectStat o, uint8_t id) override { insert_object_S(o); }
    int8_t setPinButton(uint8_t b) override { return b; }
    void ButtonPress(uint8_t b) override {}
    void ButtonRelease(uint8_t b) override {}
    void pre_sm() override {}
    void pre_sm_obj(GameObject* o, int8_t* ux, int8_t* uy,
                    int8_t* tx, int8_t* ty) override {}
    void pos_sm_obj(GameObject* o) override {}
    void pre_cl() override {}
    void pre_cl_obj(GameObject* o) override {}
    void Collision_map(GameObject* o, uint8_t t, uint8_t s,
                       uint8_t d, bool r) override {}
    void Collision_obj(GameObject* m, GameObject* s,
                       uint8_t sd, uint8_t d, bool r) override {}
    void Collision_stat(GameObject* m, GameObjectStat* s,
                        uint8_t sd, uint8_t d, bool r) override {}
    void Collision_area_obj(uint8_t t, uint16_t data, GameObject* o,
                            uint8_t s, uint8_t d, int16_t x, int16_t y,
                            uint8_t w, uint8_t h) override {}
    void Collision_area_stat(uint8_t t, uint16_t data, GameObjectStat* o,
                             uint8_t s, uint8_t d, int16_t x, int16_t y,
                             uint8_t w, uint8_t h) override {}
    void pos_cl_obj(GameObject* o) override {}
    void pre_rs() override {}
    void pre_rs_obj(GameObject* o, bool* h) override {}
    void pos_rs_obj(GameObject* o) override {}
    void pre_rs_obj_stat(GameObjectStat* o, bool* h) override {}
    void pos_rs_obj_stat(GameObjectStat* o) override {}
    void pos_rs(uint8_t layer) override {}
    void pos_rs_menu() override {}
    void pos_rs_all() override {}
    void pos_rs_el_menu(uint8_t id, uint8_t x, uint8_t y, uint8_t len) override {}
};
```

После этого можно вызывать `init(&display)` и `tick()` в `loop()`.

## Редакторы спрайтов и карт

В папке editors/ — сырые редакторы спрайтов и карт. Они были написаны
наспех с помощью нейросети и потом дошлифованы вручную. Не ждите от них
стабильности и полноты — это скорее заготовка и пример формата данных.

editors/sprite/ — редактор спрайтов, пример: example/mario_sprite.json.
editors/map/ — редактор карт, примеры: example/example_map.json и
example/example_objects.json.

## Печатная плата

В папке circuit board/ — печатная плата для мини-приставки: easy eda/ —
исходники EasyEDA, gerber/ — Gerber-файлы для производства.

Важно: последняя версия платы модифицирована от той, что заказывалась.
В частности, на плате размещён USB-порт, но линии данных от него не
разведены (только питание). Компоненты платы почти полностью взяты с
отладочной платы STM (STM32 BluePill F103C8). Перед заказом проверьте
схему и Gerber-файлы.

## Зависимости

GyverButton — кнопки (обязательна для движка).
Wire / microWire — I2C для дисплея (для примера).
STM32duino (HardwareTimer, stm32f1xx_hal_adc.h) — STM32-специфика
(только для STM32-примеров).
microOLED.h — дисплей SSD1306 (пример).
playar.h / multiTone.h — звук (STM32, пример).
battery.h — батарея (STM32, пример).

Ядро движка (Dvij.h, bitmapSTR.h, base.h, timerMsec.h) зависит только от
GyverButton и стандартных Arduino.h/Wire.h.

## Портирование на другой дисплей

Тип дисплея задаётся параметром `_TYPE_DISPLAY` шаблона `Dvij`. Движок
обращается к дисплею только через эти методы — их обязательно реализовать
в своём классе:

```cpp
class MyDisplay {
public:
    void begin();                                    // инициализация дисплея
    void clear();                                    // очистка буфера
    void setPixel(int16_t x, int16_t y, bool state); // установка пикселя (true/false)
    void invertPixel(int16_t x, int16_t y);          // инверсия пикселя
    void fillArea(uint8_t x, uint8_t y,
                  uint8_t w, uint8_t h, bool fill);  // заливка области
    void update();                                   // вывод буфера на экран
    void setInverted(bool invert);                   // инверсия всего экрана
};
```

Назначение методов:

- `begin()` — инициализация дисплея (I2C/SPI, команды контроллера). Вызывается
  один раз из `Dvij::init()`.
- `clear()` — очистка буфера в памяти. Вызывается в начале каждого кадра
  (`rsFrame()`).
- `setPixel(x, y, state)` — установка пикселя в буфере (`state = true` —
  установить, `false` — сбросить). Координаты вне экрана должны игнорироваться.
- `invertPixel(x, y)` — инверсия пикселя в буфере (XOR). Используется для
  инвертированного текста и спрайтов.
- `fillArea(x, y, w, h, fill)` — заливка прямоугольной области (`fill = true` —
  заполнить, `false` — очистить). Используется для фона под текстом и
  очистки областей.
- `update()` — вывод буфера на дисплей. Вызывается один раз в конце кадра.
- `setInverted(bool)` — инверсия всего экрана (аппаратно или программно).
  Вызывается из `Dvij::init()` и `Dvij::Ivert()`.

Пример — `MiniSSD1306` в `arduino/libraries/oled/microOLED.h` (SSD1306
128×64, I2C). Для SH1106, ST7735 (моно), e-paper и т.д. — пишется
аналогичная обёртка с теми же методами.

Затем укажите свой класс параметром шаблона:

```cpp
class MyGame : public Dvij<MyDisplay, 128, 64, ...> { ... };
```

Дополнительные методы (`getPixel()`, `toggleInverted()`, `getBuffer()` и т.п.)
не обязательны — движок их не вызывает. Они могут быть полезны вашему коду.

## Лицензия

MIT. Copyright (c) 2026 Anton Novikov (@fullnaviandroid).

## Автор

Anton Novikov — [@fullnaviandroid](https://github.com/fullnaviandroid)