/**
 * @file microOLED.h
 * @brief Обёртка SSD1306 128×64 (I2C) — пример дисплея для движка Dvij.
 *
 * Класс MiniSSD1306 реализует минимальный интерфейс, необходимый движку:
 *  - begin()        — инициализация;
 *  - clear()        — очистка буфера;
 *  - setPixel()     — установка пикселя;
 *  - invertPixel()  — инверсия пикселя;
 *  - fillArea()     — заливка области;
 *  - update()       — вывод буфера на экран;
 *  - setInverted()  — инверсия всего экрана.
 *
 * Дополнительно: getPixel(), toggleInverted(), getBufferSize(), getBuffer().
 *
 * @warning Файл — пример для SSD1306 по I2C. Для других дисплеев (SH1106,
 *          ST7735, e-paper и т.д.) нужна своя реализация с тем же интерфейсом.
 *
 * @note Это НЕ часть ядра движка Dvij. Движок обращается к дисплею только
 *       через параметр шаблона `_TYPE_DISPLAY` и перечисленные выше методы.
 *
 * @author Anton Novikov (@fullnaviandroid)
 * @date 2026
 * @license MIT
 */

#pragma once

// На AVR используется microWire (лёгкая альтернатива Wire), на остальных —
// стандартный Wire.
#if defined(__AVR__)
#include <microWire.h>
#else
#include <Wire.h>
#endif

// Обёртка SSD1306 128×64 по I2C.
//
// Приватные поля:
//  WIDTH, HEIGHT   — размеры экрана (128×64);
//  PAGES           — количество страниц (HEIGHT / 8 = 8);
//  BUFFER_SIZE     — размер буфера (WIDTH * PAGES = 1024 байта);
//  buffer[]        — буфер изображения (1 бит на пиксель, постранично);
//  i2c_addr        — I2C-адрес дисплея (по умолчанию 0x3C);
//  inverted        — флаг инверсии.
//
// Формат буфера: страницы по 8 пикселей. Пиксель (x, y) лежит в байте
// buffer[x + (y / 8) * WIDTH], бит (y % 8). Это стандартный формат SSD1306
// для горизонтальной адресации.
class MiniSSD1306 {
private:
    static const uint8_t WIDTH = 128;
    static const uint8_t HEIGHT = 64;
    static const uint8_t PAGES = HEIGHT / 8;
    static const uint16_t BUFFER_SIZE = WIDTH * PAGES;

    uint8_t buffer[BUFFER_SIZE];
    uint8_t i2c_addr;
    bool inverted;
    
    // Отправляет одну команду в SSD1306.
    // Control byte 0x00 — «команда» (в отличие от 0x40 — «данные»).
    void sendCommand(uint8_t cmd) {
        Wire.beginTransmission(i2c_addr);
        Wire.write(0x00); // Control byte: command
        Wire.write(cmd);
        Wire.endTransmission();
    }
    
    // Отправляет две команды подряд (для команд с аргументом).
    void sendCommand(uint8_t cmd1, uint8_t cmd2) {
        Wire.beginTransmission(i2c_addr);
        Wire.write(0x00);
        Wire.write(cmd1);
        Wire.write(cmd2);
        Wire.endTransmission();
    }
    
    // Отправляет три команды подряд (для команд с двумя аргументами).
    void sendCommand(uint8_t cmd1, uint8_t cmd2, uint8_t cmd3) {
        Wire.beginTransmission(i2c_addr);
        Wire.write(0x00);
        Wire.write(cmd1);
        Wire.write(cmd2);
        Wire.write(cmd3);
        Wire.endTransmission();
    }
    
public:
    // Конструктор.
    //  addr — I2C-адрес дисплея (по умолчанию 0x3C).
    // Инициализирует поля; реальная инициализация — в begin().
    MiniSSD1306(uint8_t addr = 0x3C) : i2c_addr(addr), inverted(false) {}
    
    // Инициализирует дисплей.
    //  - запускает I2C на 800 кГц (высокая скорость);
    //  - отправляет последовательность команд инициализации SSD1306;
    //  - очищает буфер и выводит его на экран.
    //
    // @note Последовательность команд — стандартная для SSD1306 128×64.
    void begin() {
        Wire.begin();
        Wire.setClock(800000); // Высокая скорость I2C
        
        // Базовая инициализация SSD1306
        sendCommand(0xAE); // Display OFF
        
        sendCommand(0xD5, 0x80); // Set display clock divide ratio
        sendCommand(0xA8, 0x3F); // Set multiplex ratio (64-1)
        sendCommand(0xD3, 0x00); // Set display offset
        sendCommand(0x40);       // Set start line address 0
        sendCommand(0x8D, 0x14); // Enable charge pump
        sendCommand(0x20, 0x00); // Horizontal addressing mode
        sendCommand(0xA1);       // Segment re-map normal
        sendCommand(0xC8);       // COM output scan direction normal
        sendCommand(0xDA, 0x12); // COM pins hardware configuration
        sendCommand(0x81, 0xCF); // Set contrast
        sendCommand(0xD9, 0xF1); // Set pre-charge period
        sendCommand(0xDB, 0x40); // Set VCOMH deselect level
        sendCommand(0xA4);       // Entire display ON (resume)
        sendCommand(0xA6);       // Set normal display
        sendCommand(0xAF);       // Display ON
        
        clear();
        update();
    }
    
    // Очищает буфер (заполняет нулями). На экран не выводит — для этого
    // нужен update().
    void clear() {
        memset(buffer, 0, BUFFER_SIZE);
    }
    
    // Устанавливает пиксель в буфере.
    //  x, y  — координаты (0..WIDTH-1, 0..HEIGHT-1);
    //  state — true: установить, false: сбросить.
    //
    // @note Выход за границы экрана игнорируется (return).
    // @note Буфер постраничный: индекс = x + (y / 8) * WIDTH, бит = y % 8.
    void setPixel(int16_t x, int16_t y, bool state = true) {
        if (x >= WIDTH || y >= HEIGHT || x < 0 || y < 0) return;
        
        uint16_t index = x + (y / 8) * WIDTH;
        if (state) {
            buffer[index] |= (1 << (y % 8));
        } else {
            buffer[index] &= ~(1 << (y % 8));
        }
    }
    
    // Инвертирует пиксель в буфере (XOR).
    //  x, y — координаты.
    //
    // @note Выход за границы игнорируется.
    void invertPixel(int16_t x, int16_t y) {
      if (x >= WIDTH || y >= HEIGHT || x < 0 || y < 0) return;
      
      uint16_t index = x + (y / 8) * WIDTH;
      buffer[index] ^= (1 << (y % 8));
  }

    // Возвращает состояние пикселя из буфера.
    //  x, y — координаты.
    // @return true, если пиксель установлен; false — если сброшен или
    //         координаты вне экрана.
    bool getPixel(int16_t x, int16_t y) {
        if (x >= WIDTH || y >= HEIGHT || x < 0 || y < 0) return false;
        
        uint16_t index = x + (y / 8) * WIDTH;
        return bitRead(buffer[index], y % 8);
    }
    
    // Устанавливает инверсию дисплея (аппаратно, командой 0xA6/0xA7).
    //  invert — true: инвертированный, false: обычный.
    //
    // @note Инверсия аппаратная — буфер не меняется. Движок вызывает этот
    //       метод из init() и Ivert().
    void setInverted(bool invert) {
        inverted = invert;
        sendCommand(inverted ? 0xA7 : 0xA6);
    }
    
    // Переключение режима инвертирования
    void toggleInverted() {
        setInverted(!inverted);
    }
    
    // Выводит буфер на дисплей.
    //  segm — если 1, устанавливает область вывода (весь экран);
    //         если 0 — не устанавливает (для частичного обновления).
    //
    // Алгоритм:
    //  1. Если segm == 1 — команды 0x21 (column range) и 0x22 (page range)
    //     задают область вывода (0..WIDTH-1, 0..PAGES-1).
    //  2. Открывает I2C-транзакцию с control byte 0x40 («данные»).
    //  3. Передаёт буфер по 30 байт (ограничение буфера I2C на некоторых
    //     платформах), перезапуская транзакцию каждые 30 байт.
    void update(uint8_t segm=1) {
        // Установка области вывода (весь экран)
        if(segm==1){
            sendCommand(0x21, 0, WIDTH - 1); // Column address range
            sendCommand(0x22, 0, PAGES- 1); // Page address range
        }
        // Начало передачи данных
        Wire.beginTransmission(i2c_addr);
        Wire.write(0x40); // Control byte: data
        
        // Передача всего буфера с учетом ограничений I2C
        for (uint16_t i = 0; i < BUFFER_SIZE; i++) {
            Wire.write(buffer[i]);
            
            // Перезапуск передачи каждые 30 байт (ограничение буфера I2C)
            if (i % 30 == 29 && i < BUFFER_SIZE - 1) {
                Wire.endTransmission();
                Wire.beginTransmission(i2c_addr);
                Wire.write(0x40);
            }
        }
        Wire.endTransmission();
    }
    
    // Возвращает размер буфера (1024 байта для 128×64).
    uint16_t getBufferSize() {
        return BUFFER_SIZE;
    }
    
    // Возвращает указатель на буфер (для продвинутой работы — например,
    // прямой записи или чтения).
    uint8_t* getBuffer() {
        return buffer;
    }
    
    // Заливает прямоугольную область.
    //  x, y         — координаты левого верхнего угла;
    //  width, height — размеры;
    //  fill         — true: залить (установить пиксели), false: очистить.
    //
    // @note Выход за границы экрана обрезается (i < WIDTH, j < HEIGHT).
    // @note Используется движком для очистки/заливки областей (например,
    //       фона под текстом в rs_string()).
    void fillArea(uint8_t x, uint8_t y, uint8_t width, uint8_t height, bool fill = true) {
        for (uint8_t i = x; i < x + width && i < WIDTH; i++) {
            for (uint8_t j = y; j < y + height && j < HEIGHT; j++) {
                setPixel(i, j, fill);
            }
        }
    }
};
