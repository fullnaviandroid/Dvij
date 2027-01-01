/**
 * @file mario.h
 * @brief Пример игры на движке Dvij (платформа: STM32 BluePill F103C8).
 *
 * Демонстрирует использование движка:
 *  - наследование от Dvij<...> с конкретными параметрами;
 *  - реализация виртуальных методов (initGame, ButtonPress, Collision_*,
 *    pre_sm, pre_rs, pos_rs и т.д.);
 *  - подключение дисплея (MiniSSD1306), звука (player), батареи (BatteryMonitor);
 *  - работа с картой, спрайтами, коллизиями, меню.
 *
 * @warning Пример платформозависим: использует STM32duino-специфичные функции
 *          (HardwareTimer, PA0/PA1/PB8..., SystemClock_Config_m). На AVR/ESP
 *          потребуется адаптация (пины, таймеры, звук).
 *
 * @note Это НЕ часть ядра движка. Движок — в Dvij.h и dvij_context/bitmapSTR.h.
 *
 * @author Anton Novikov (@fullnaviandroid)
 * @date 2026
 * @license MIT
 */

// Номера кнопок (индексы в массиве buttons[] движка).
#define BUTTON_START 0
#define BUTTON_LEFT 1
#define BUTTON_RIGHT 2
#define BUTTON_A 3
#define BUTTON_B 4
#define BUTTON_UP 5
#define BUTTON_DOWN 6

// Базовый интервал для проигрывателя (мс). Одна единица duration/pause
// в music.h/sound.h = BitInterval мс.
#define BitInterval 20

// Пины кнопок для AVR (Arduino Uno/Nano).
#if defined(__AVR__)
  #define PIN_BUTTON_START 2
  #define PIN_BUTTON_LEFT 7
  #define PIN_BUTTON_RIGHT 5
  #define PIN_BUTTON_A 3
  #define PIN_BUTTON_B 4
#endif

// Пины кнопок для ESP32.
#if defined(ESP32)
  #define PIN_BUTTON_START 13
  #define PIN_BUTTON_LEFT 25
  #define PIN_BUTTON_RIGHT 27
  #define PIN_BUTTON_A 12
  #define PIN_BUTTON_B 14
#endif

// Пины кнопок для STM32 BluePill F103C8.
#if defined(ARDUINO_BLUEPILL_F103C8)

  #define PIN_BUTTON_START PB8
  #define PIN_BUTTON_LEFT PB4
  #define PIN_BUTTON_RIGHT PA15
  #define PIN_BUTTON_UP PB5
  #define PIN_BUTTON_DOWN PB3
  #define PIN_BUTTON_A PA12
  #define PIN_BUTTON_B PB9
#endif

// Адрес заводского калибровочного значения VREFINT в памяти STM32F103.
// Используется BatteryMonitor (battery.h).
static const uint16_t VREFINT_CAL_ADDRT = 0x1FFFF7BA;
uint16_t _vrefintCalT = *(uint16_t*)VREFINT_CAL_ADDRT;

//Подключение основной библиотеки движка
#include "Dvij.h"

// Дополнительные библиотеки для игры (примеры для STM32).
#include "libraries\oled\microOLED.h"
#include "libraries\battery\battery.h"
#include "libraries\player\playar.h"


// Данные игры: спрайты, музыка, звуки.
#include "games_context\mario_data\sprite.h"
#include "games_context\mario_data\music.h"
#include "games_context\mario_data\sound.h"

// Строки главного меню.
const char* MENU_START[] = {
    "START",
    "POWER SAVING",
    "SOUND",
    "MUSIC"
};

// Строки меню паузы.
const char* MENU_PAUSE[] = {
    "CONTINUE",
    "RESTART",
    "POWER SAVING",
    "SOUND",
    "MUSIC"
};

// Строки меню низкого заряда (в текущей реализации не используются —
// см. закомментированный блок в pos_rs_all()).
const char* MENU_LOW_BAT[] = {
    "  TYRN OFF",
    "LOW  BATTERY"
};

// Монитор батареи: пин делителя PA0, пин зарядки PA1, коэффициент 2.0,
// 4 усреднения.
BatteryMonitor battery(PA0, PA1, 2.0f, 4);

// Проигрыватель: 2 канала, базовый интервал BitInterval мс.
player<2, BitInterval> Player;

// Таймер для «бита» проигрывателя (TIM3).
static HardwareTimer *TimerBit = NULL;

// Динамический объект игры: расширяет object_G полем timer.
class GameObject: public object_G{
  public:
    uint8_t timer=0;
};

// Статичный объект игры: расширяет object_S полем timer.
class GameObjectStat: public object_S{
  public:
    uint8_t timer=0;
};

// Колбэк таймера Bit — вызывает Player.Bit() (обработка одного «бита»
// проигрывателя). Привязывается к TIM3 в initGame()
void Bit() {
    Player.Bit();
}

// Основной класс игры. Наследует Dvij с параметрами:
//  MiniSSD1306   — тип дисплея;
//  128, 64       — размер экрана;
//  16            — разрешение тайла карты (_MAP_RES);
//  10            — целевой FPS (_FRAME);
//  1             — слоёв рендеринга (_LAYER);
//  8             — динамических объектов (_COUNT_OBJ);
//  16            — статичных объектов (_COUNT_OBJ_STAT);
//  3             — область коллизий (_AREA_COLL);
//  7             — кнопок (_COUNT_BUTTON);
//  GameObject    — тип динамического объекта;
//  GameObjectStat — тип статичного объекта.
//
// Поля:
//  prig   — флаг «на земле» (используется для прыжка);
//  prMap  — переключатель карты (compressedMap / objectMap2Mario);
//  lev_bat — уровень заряда (0..4);
//  bat_vol — напряжение АКБ (мВ).
class GameClass: public Dvij<MiniSSD1306, 128, 64, 16, 10, 1, 8, 16, 3, 7, GameObject, GameObjectStat>{
  public:
    bool prig=false;
    bool prMap=true;
    uint8_t lev_bat=3;
    uint16_t bat_vol=4200;

    // Запускает игру: сбрасывает объекты, загружает карту, создаёт игрока,
    // запускает музыку.
    //
    // @note prMap переключает карту: сначала compressedMap (80×6, RLE),
    //       потом objectMap2Mario (8×6, без сжатия). Это демонстрация
    //       обоих режимов.
    void Start(){
      for (uint8_t ObjG=0; ObjG<8; ObjG++) {
        reset_object(ObjG);
      }
      for (uint8_t ObjS=0; ObjS<16; ObjS++) {
        reset_object_stat(ObjS);
      }

      if(prMap){
        set_data_map(compressedMap, 80, 6, true);
      }else{
        set_data_map(objectMap2Mario, 8, 6);
      }
      prMap=!prMap;

      map_x=0;
      map_y=0;

      objects[0].type=1;
      objects[0].sprite=0;
      objects[0].x=20;
      objects[0].y=0;
      objects[0].sk_x=0;
      objects[0].sk_y=0;
      objects[0].usk_x=0;
      objects[0].trm_x=1;
      objects[0].usk_y=3;
      objects[0].layer=0;


      for (uint8_t ObjM=0; ObjM<8; ObjM++) {
        objects[ObjM].st_x=objects[ObjM].x;
        objects[ObjM].st_y=objects[ObjM].y;
      }

      Player.setSound(0, marioTheme, 160);
    }

    // Обновляет уровень заряда батареи (lev_bat) по напряжению (bat_vol).
    //  bat_vol == 5000 (зарядка идёт) → lev_bat = 4;
    //  > 4000 → 3;
    //  > 3500 → 2;
    //  > 3100 → 1;
    //  иначе  → 0.
    //
    // Гистерезис (±50 мВ)防止 «дребезга» уровня при колебаниях напряжения.
    void stat_bat(){
      bat_vol=battery.getVoltageMV();
      if(bat_vol==5000){
        lev_bat=4;
      }else if(bat_vol>4000+(lev_bat<3?50:0)){
        lev_bat=3;
      }else if(bat_vol>3500+(lev_bat<2?50:0)){
        lev_bat=2;
      }else if(bat_vol>3100+(lev_bat<1?50:0)){
        lev_bat=1;
      }else{
        lev_bat=0;
      }
    }

    // Рисует индикатор батареи в правом верхнем углу.
    //  - корпус: fillArea(113, 2, 13, 9, true);
    //  - «носик»: fillArea(111, 5, 2, 3, true);
    //  - заполнение: batKR сегментов по 4 пикселя.
    //
    // @note batKR = lev_bat; если lev_bat == 4 (зарядка) — мигает
    //       (batKR = ani_timer4).
    void rs_Bat(){
      
      uint8_t batKR=lev_bat;
      if(batKR==4){
        batKR=ani_timer4;
      }
      display->fillArea(111, 5, 2, 3, true);
      display->fillArea(113, 2, 13, 9, true);
      for(uint8_t i=0; i<batKR; i++){
        display->fillArea(114+(i*4), 3, 3, 7, false);
      }
    }

    // Инициализация игры (вызывается движком из init()).
    //  - Player.init() — инициализация проигрывателя;
    //  - настройка каналов tone на TIM1 (PB0/PB1) и TIM2 (PA6/PA7);
    //  - TimerBit на TIM3 с частотой 1000/BitInterval Гц → Bit();
    //  - set_data_bitmap() — спрайты и типы объектов;
    //  - set_data_menu() — главное меню;
    //  - selected_menu = 1, rejim_render = 0 — старт в меню.
    void initGame() override {
      Player.init();
      Player.channels[0].TTone.init(PB0, PB1, TIM1);
      Player.channels[1].TTone.init(PA6, PA7, TIM2);
      pinMode(LED_BUILTIN, OUTPUT);

      TimerBit = new HardwareTimer(TIM3);

      TimerBit->setOverflow(1000/BitInterval, HERTZ_FORMAT);
      TimerBit->attachInterrupt(Bit);
      TimerBit->resume();

      set_data_bitmap(objectTypesMario, spritesMario, spriteBitmapsMario);

      set_data_menu(MENU_START, 4, 1, 40 , 10);
      selected_menu=1;
      rejim_render=0;
    }

    // Возвращает номер пина для кнопки по индексу. Используется движком
    // в initButtons().
    int8_t setPinButton(uint8_t indexButton) override {
      if(indexButton==BUTTON_START){
        return PIN_BUTTON_START;
      }else if(indexButton==BUTTON_LEFT){
        return PIN_BUTTON_LEFT;
      }else if(indexButton==BUTTON_RIGHT){
        return PIN_BUTTON_RIGHT;
      }else if(indexButton==BUTTON_A){
        return PIN_BUTTON_A;
      }else if(indexButton==BUTTON_B){
        return PIN_BUTTON_B;
      }else if(indexButton==BUTTON_UP){
        return PIN_BUTTON_UP;
      }else if(indexButton==BUTTON_DOWN){
        return PIN_BUTTON_DOWN;
      }
    }

    // Обрабатывает нажатие кнопки.
    // В игре (rejim_render > 2):
    //  - START — пауза (меню MENU_PAUSE, rejim_render = 1);
    //  - LEFT/RIGHT — движение игрока (usk_x = ±2);
    //  - A/B — прыжок (sk_y = -16), если игрок на земле (!prig).
    // В меню (rejim_render <= 2):
    //  - START — выбор пункта (Start/Ivert/Mute/Play/Restart);
    //  - UP/DOWN — навигация по меню.
    void ButtonPress(uint8_t indexButton) override {
      if(rejim_render>2){
        if(indexButton==BUTTON_START){
          Player.Pause(0);
          set_data_menu(MENU_PAUSE, 5, 2, 40, 10);
          selected_menu=1;
          rejim_render=1;
        }else if(indexButton==BUTTON_LEFT){
          objects[0].nap_x=true;
          objects[0].usk_x=-2;
        }else if(indexButton==BUTTON_RIGHT){
          objects[0].nap_x=false;
          objects[0].usk_x=2;
        }else if(indexButton==BUTTON_A){
          if(!prig){
            objects[0].sk_y=-16;
            Player.setSound(1, testJ, 20, 1);
          }
        }else if(indexButton==BUTTON_B){
          if(!prig){
            objects[0].sk_y=-16;
            Player.setSound(1, testJ, 20, 1);
          }
        }
      }else{
        if(indexButton==BUTTON_START){
          if(id_menu==1){
            if(selected_menu==1){
              Start();
              rejim_render=3;
            }else if(selected_menu==2){
              Ivert();
            }else if(selected_menu==3){
              Player.Mute(1);
            }else if(selected_menu==4){
              Player.Mute(0);
            }
          }else if(id_menu==2){
            if(selected_menu==1){
              Player.Play(0);
              rejim_render=3;
            }else if(selected_menu==2){
              Start();
              rejim_render=3;
            }else if(selected_menu==3){
              Ivert();
            }else if(selected_menu==4){
              Player.Mute(1);
            }else if(selected_menu==5){
              Player.Mute(0);
            }
          }
        }else if(indexButton==BUTTON_LEFT){
          
        }else if(indexButton==BUTTON_RIGHT){
          
        }else if(indexButton==BUTTON_UP){
          if(selected_menu>1){
            --selected_menu;
          }
        }else if(indexButton==BUTTON_DOWN){
          if(selected_menu<length_menu){
            ++selected_menu;
          }
        }
      }
    }

    // Обрабатывает отпускание кнопки
    void ButtonRelease(uint8_t indexButton) override {
      if(indexButton==BUTTON_START){
        
      }else if(indexButton==BUTTON_LEFT){
        objects[0].usk_x=0;
      }else if(indexButton==BUTTON_RIGHT){
        objects[0].usk_x=0;
      }else if(indexButton==BUTTON_A){
        
      }else if(indexButton==BUTTON_B){
        
      }
    }

    // Вызывается при создании динамического объекта из карты.
    // Настраивает врагов (type == 2): скорость, гравитацию, направление.

    void initObjectG(GameObject new_object, uint8_t IdObject) override {
      if(new_object.type==2){
        new_object.sk_x=-1;
        new_object.usk_x=0;
        new_object.trm_x=0;
        new_object.usk_y=3;
        new_object.nap_x=true;
      }
      insert_object_G(new_object);
    }

    // Вызывается при создании статичного объекта из карты.
    void initObjectS(GameObjectStat new_object, uint8_t IdObject) override {
      insert_object_S(new_object);
    }

    // Столкновение динамического объекта с тайлом карты.
    void Collision_map(GameObject* ObjectM, uint8_t type, uint8_t side, uint8_t depth, bool repeat=false) override {
      if(type==1){
        if(ObjectM->type==1){
          if(side==COLLISION_BOTTOM){
            prig=false;
            ObjectM->y-=depth;
            ObjectM->sk_y=0;
          }else if(side==COLLISION_TOP){
            ObjectM->y+=depth;
            ObjectM->sk_y=0;
          }else if(side==COLLISION_LEFT){
            ObjectM->x+=depth;
            ObjectM->sk_x=0;
          }else if(side==COLLISION_RIGHT){
            ObjectM->x-=depth;
            ObjectM->sk_x=0;
          }
        }else if(ObjectM->type<200){
          if(side==COLLISION_BOTTOM){
            ObjectM->y-=depth;
            ObjectM->sk_y=0;
          }else if(side==COLLISION_TOP){
            ObjectM->y+=depth;
            ObjectM->sk_y=0;
          }else if(side == COLLISION_LEFT){
            ObjectM->x+=depth;
            ObjectM->sk_x=-ObjectM->sk_x;
            ObjectM->nap_x=false;
          }else if(side == COLLISION_RIGHT){
            ObjectM->x-=depth;
            ObjectM->sk_x=-ObjectM->sk_x;
            ObjectM->nap_x=true;
          }
        }
      }
    }

    // Столкновение двух динамических объектов.
    void Collision_obj(GameObject* ObjectM, GameObject* ObjectS, uint8_t side, uint8_t depth, bool repeat=false) override {
      if(ObjectM->type==1){
        // Контакт с активным противником
        if(ObjectS->type<100){
          if(side==COLLISION_BOTTOM){
            ObjectM->y-=depth;
            ObjectM->sk_y=-8;
            Player.setSound(1, testJ, 20, 1);
          }else{
            ObjectM->sk_y=-16;
            ObjectM->sk_x=0;
            ObjectM->type=200;
            ObjectM->timer=30;
            Player.Stop(0);
            Player.setSound(1, deathSound, 40, 1);
          }
        }else  if(ObjectS->type<200){
          if(side==COLLISION_BOTTOM){
            ObjectM->y-=depth;
            ObjectM->sk_y=-8;
          }
        }
      }else if(ObjectM->type==2){
        //Столкновение с другими противниками
        if(ObjectS->type<200){
          if(side==COLLISION_BOTTOM){
            ObjectM->y-=depth;
            ObjectM->sk_y=-4;
          }else if(side==COLLISION_TOP){
            
          }else if(side==COLLISION_LEFT){
            ObjectM->x+=depth;
            ObjectM->sk_x=abs(ObjectM->sk_x);
            ObjectM->nap_x=false;
          }else if(side==COLLISION_RIGHT){
            ObjectM->x-=depth;
            ObjectM->sk_x=-abs(ObjectM->sk_x);
            ObjectM->nap_x=true;
          }
        }
        // Событие смерти
        if(ObjectS->type==1){
          if(side==COLLISION_TOP){
            ObjectM->y+=8;
            ObjectM->sk_x=0;
            ObjectM->type=199;
            ObjectM->sprite=9;
          }
        }
      }else if(ObjectM->type==3){
        //Столкновение с другими противниками
        if(ObjectS->type<200){
          if(side==COLLISION_BOTTOM){
            ObjectM->y-=depth;
            ObjectM->sk_y=-4;
          }else if(side==COLLISION_TOP){
            
          }else if(side==COLLISION_LEFT){
            ObjectM->x+=depth;
            ObjectM->sk_x=abs(ObjectM->sk_x);
            ObjectM->nap_x=false;
          }else if(side==COLLISION_RIGHT){
            ObjectM->x-=depth;
            ObjectM->sk_x=-abs(ObjectM->sk_x);
            ObjectM->nap_x=true;
          }
        }
        // Событие опанцеривания
        if(ObjectS->type==1){
          if(side==COLLISION_TOP){
            ObjectM->y+=10;
            ObjectM->sk_x=0;
            ObjectM->type=103;
            ObjectM->sprite=13;
          }
        }
      }else if(ObjectM->type==103){

        if(ObjectM->sk_x==0){
          if(ObjectS->type==1){
            if(side==COLLISION_TOP){
              ObjectM->sk_x=0;
            }else if(side==COLLISION_LEFT){
              ObjectM->x+=depth;
              ObjectM->sk_x=6;
              ObjectM->nap_x=false;
              Player.setSound(1, testJ, 20, 1);
            }else if(side==COLLISION_RIGHT){
              ObjectM->x-=depth;
              ObjectM->sk_x=-6;
              ObjectM->nap_x=true;
              Player.setSound(1, testJ, 20, 1);
            }
          }
        }else{
          if(ObjectS->type<200){
            if(side==COLLISION_TOP){
              ObjectM->sk_x=0;
            }else if(side==COLLISION_LEFT){
              ObjectS->sk_y=-16;
              ObjectS->sk_x=-4;
              ObjectS->type=200;
              ObjectS->timer=30;
              Player.setSound(1, testJ, 20, 1);
            }else if(side==COLLISION_RIGHT){
              ObjectS->sk_y=-16;
              ObjectS->sk_x=4;
              ObjectS->type=200;
              ObjectS->timer=30;
              Player.setSound(1, testJ, 20, 1);
            }
          }
        }
      }
    }

    void Collision_stat(GameObject* ObjectM, GameObjectStat* ObjectS, uint8_t side, uint8_t depth, bool repeat=false) override {}

    void Collision_area_obj(uint8_t arae_type, uint16_t arae_data, GameObject* ObjectS, uint8_t side, uint8_t depth, int16_t arae_x, int16_t arae_y, uint8_t area_width, uint8_t area_height) override{}

    void Collision_area_stat(uint8_t arae_type, uint16_t arae_data, GameObjectStat* ObjectS, uint8_t side, uint8_t depth, int16_t arae_x, int16_t arae_y, uint8_t area_width, uint8_t area_height) override{}

    // Пользовательская логика до движения объектов.
    //  - Если игрок упал ниже y > 96 — смерть (type = 200, timer = 5);
    //  - Для каждого объекта: если timer > 0 — уменьшить; иначе если
    //    type == 200 — сбросить (reset_object), а если это игрок (ObjM == 0) —
    //    Start() (рестарт);
    //  - Если type == 199 — обнулить (удалить объект).
    void pre_sm() override{
      if(objects[0].y>96 and objects[0].type!=200){
        objects[0].type=200;
        objects[0].timer=5;
      }

      for (uint8_t ObjM=0; ObjM<8; ObjM++) {

        if(objects[ObjM].timer>0){
          --objects[ObjM].timer;
        }else{
          if(objects[ObjM].type==200){
            reset_object(ObjM);
            if(ObjM==0){
              Start();
            }
          }
        }

        if(objects[ObjM].type==199){
          objects[ObjM].type=0;
        }
      }
    }

    void pos_cl_obj(GameObject* Object) override{}


    void pre_sm_obj(GameObject* ObjectM, int8_t* rs_usk_x, int8_t* rs_usk_y, int8_t* rs_trm_x, int8_t* rs_trm_y) override {}

    void pos_sm_obj(GameObject* ObjectM) override{}

    // Пользовательская логика до коллизий.
    //  - prig = true (по умолчанию «на земле»);
    //  - если игрок левее map_x — прижать к map_x, sk_x = 0;
    //  - если игрок правее map_x + 40 — сдвинуть камеру (map_x += poz_e_x - 40).
    //
    // @note 40 — «мёртвая зона» камеры по X (игрок может уйти на 40 пикселей
    //       вправо, потом камера начинает двигаться).
    void pre_cl() override{
      int16_t poz_e_x=objects[0].x-map_x;
      prig=true;
      if(poz_e_x<0){objects[0].x=map_x;objects[0].sk_x=0;}
      if(poz_e_x>40){map_x=map_x+(poz_e_x-40);}
    }
    
    void pre_cl_obj(GameObject* Object) override{}

    // Пользовательская логика до рендера.
    //  - stat_bat() — обновить уровень батареи;
    //  - вертикальная камера: если игрок ниже map_y + 8 — сдвинуть map_y;
    //    если выше — сдвинуть обратно; ограничить map_y [0, 24];
    //  - выбор спрайта игрока:
    //    - sk_x == 0 → sprite = 0 (стоит);
    //    - prig → sprite = 10 (на земле, идёт);
    //    - иначе → sprite = 1 (в прыжке).
    void pre_rs() override{
      stat_bat();
      
      int16_t poz_e_y=objects[0].y-map_y;
      if(8<poz_e_y){map_y=map_y+poz_e_y-8;}
      if(8>poz_e_y){map_y=map_y-(8-poz_e_y);}
      if(map_y<0)map_y=0;
      if(map_y>24)map_y=24;

      if(objects[0].sk_x==0){
        objects[0].sprite=0;
      }else if(prig){
        objects[0].sprite=10;
      }else{
        objects[0].sprite=1;
      }
    }

    void pre_rs_obj(GameObject* Object, bool* hidden) override{}

    void pos_rs_obj(GameObject* Object) override{}

    void pre_rs_obj_stat(GameObjectStat* Object, bool* hidden) override{}

    void pos_rs_obj_stat(GameObjectStat* Object) override{}

    // Пользовательский рендер после слоя.
    // Для layer == 0 — рисует индикатор батареи (rs_Bat()).
    void pos_rs(uint8_t layer=0) override{
      if(layer==0){
        //rsch(0);

        //rs_numbers(bat_vol, 5, 15, true);
        //rs_numbers(battery.getVoltageMV(), 5, 25, true);
        //rs_numbers(battery.vrefint_raw, 5, 35, true);
        rs_Bat();
        
        //rs_string("HELLOW WORLD", 5, 35, true);
      }
      //rs_sprite(1, 0, 30);
      //rs_numbers(data[1], 12, 0, true);
    }

    void pos_rs_menu() override {
      
    }

    // Пользовательский рендер после всего.
    // В текущей реализации — пусто (закомментирован блок проверки низкого
    // заряда и переключения на MENU_LOW_BAT).
    void pos_rs_all() override {
      //if(bat_vol<3000 && id_menu!=99){
      //    set_data_menu(MENU_LOW_BAT, 2, 99, 40 , 10);
      //    selected_menu=0;
      //    rejim_render=0;
      //    Player.setSound(0, sound_low_battary, 40, 1);
      //}
    }
    
    // Дополнительный рендер элементов меню.
    // Для id_menu == 1 (MENU_START):
    //  - id_el == 2 — «ON/OFF» для POWER SAVING (InvertedDisplay);
    //  - id_el == 3 — «ON/OFF» для SOUND (Player.channels[1].mute);
    //  - id_el == 4 — «ON/OFF» для MUSIC (Player.channels[0].mute).
    // Для id_menu == 2 (MENU_PAUSE) — аналогично, но id_el сдвинуты на 1
    // (т.к. в MENU_PAUSE добавлен пункт CONTINUE).
    void pos_rs_el_menu(uint8_t id_el, uint8_t x_el, uint8_t y_el, uint8_t len_el) override {
      if(id_menu==1 && id_el==2){
        rs_string(InvertedDisplay?"OFF":"ON", x_el+(len_el*4)+4, y_el, true);
      }else if(id_menu==1 && id_el==3){
        rs_string(Player.channels[1].mute?"OFF":"ON", x_el+(len_el*4)+4, y_el, true);
      }else if(id_menu==1 && id_el==4){
        rs_string(Player.channels[0].mute?"OFF":"ON", x_el+(len_el*4)+4, y_el, true);
      }else if(id_menu==2 && id_el==3){
        rs_string(InvertedDisplay?"OFF":"ON", x_el+(len_el*4)+4, y_el, true);
      }else if(id_menu==2 && id_el==4){
        rs_string(Player.channels[1].mute?"OFF":"ON", x_el+(len_el*4)+4, y_el, true);
      }else if(id_menu==2 && id_el==5){
        rs_string(Player.channels[0].mute?"OFF":"ON", x_el+(len_el*4)+4, y_el, true);
      }
    }
};