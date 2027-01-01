/**
 * @file Dvij.h
 * @brief Dvij — 2D-движок для монохромных OLED-дисплеев.
 *
 * Возможности:
 *  - тайловая карта с горизонтальным или вертикальным скроллингом;
 *  - спрайты: анимация (до 4 кадров), прозрачность, поворот 90°/180°/270°,
 *    отражение по X/Y, повтор (repeat_x / repeat_y);
 *  - коллизии: объект–карта, объект–объект, объект–статичный объект, зоны (area);
 *  - физика: ускорение (usk), трение (trm), скорость (sk);
 *  - меню с навигацией и обработкой кнопок (GyverButton);
 *  - встроенный шрифт 3×5 (A–Z, 0–9, `>`, `=`, `*`, `-`) и цифры.
 *
 * Движок — шаблонный класс. Конкретные типы дисплея, объектов и параметры
 * (размер экрана, разрешение тайла, количество объектов и т.д.) задаются
 * при наследовании.
 *
 * Порядок вызовов за кадр (см. rsFrame()):
 *   ani_sm → pre_sm → smesh → pre_cl → getCollMap ×2 → getCollObj
 *   → load_object → pre_rs → clear → rs_global+pos_rs (по слоям)
 *   → rs_menu+pos_rs_menu (если rejim_render<=2) → pos_rs_all → update
 *
 * Тип дисплея задаётся параметром `_TYPE_DISPLAY`. От класса дисплея
 * требуются методы: begin(), clear(), setPixel(x,y,state), invertPixel(x,y),
 * fillArea(x,y,w,h,fill), update(), setInverted(bool).
 *
 * Зависимости:
 *  - libraries/additional/base.h      — getBitData/setBitData/abs/sign;
 *  - libraries/additional/timerMsec.h — таймер кадров;
 *  - GyverButton.h                    — кнопки (внешняя библиотека);
 *  - dvij_context/bitmapSTR.h         — SpriteData, ObjectTypeData, SpriteGabarit.
 *
 * @warning Движок использует PROGMEM и pgm_read_byte/word — рассчитан на
 *          AVR/STM32/ESP с отдельным адресным пространством Flash.
 *
 * @author Anton Novikov (@fullnaviandroid)
 * @date 2026
 * @license MIT
 */
#pragma once

// Стороны столкновения. Кодируют сторону и одновременно являются битовой
// маской: старший бит — горизонталь/вертикаль, младший — направление.
// Это позволяет получать противоположную сторону через side ^ 1
#define COLLISION_NONE    B00000000
#define COLLISION_LEFT    B10000000
#define COLLISION_RIGHT   B10000001
#define COLLISION_TOP     B01000000
#define COLLISION_BOTTOM  B01000001
#define COLLISION_HOR     B10000000
#define COLLISION_VER     B01000000

// Ориентация спрайта. 90°/270° реализованы как поворот + отражение
#define GRAD_0    0
#define GRAD_90   1
#define GRAD_180  2
#define GRAD_270  3

// Чтение байта из PROGMEM по индексу. Не используется в движке, оставлен
// для совместимости.
#define progmem_data(arr, index) pgm_read_byte(&arr[index])



//Подключение дополнительных библиотек для движка
#include "libraries\additional\base.h"
#include "libraries\additional\timerMsec.h"

//Подключение библиотеки кнопок "Низкий поклон Гайверу по мне лучшая и универсальная библиотека"
#include <GyverButton.h>

// Подключение описаниея структуры спрайтов
#include "dvij_context\bitmapSTR.h"


//Отладочные переменные
//long int tt=0;
//uint16_t data[10];

// Битмапы цифр 3×5: по 2 байта на цифру, 10 цифр = 20 байт.
// Формат: 15 бит на цифру, MSB first. Используется rs_number()/rs_numbers().
const uint8_t numberBitmaps[] PROGMEM = {
    B11110110, B11011110, B00100100, B10010010, B11100111, B11001110, 
    B11100111, B10011110, B10110111, B10010010, B11110011, B10011110, 
    B11110011, B11011110, B11100100, B10010010, B11110111, B11011110, 
    B11110111, B10011110
};

// Битмапы символов 3×5: по 2 байта на символ, 30 символов = 60 байт.
// Индексы: A–Z → 0..25, '>' → 26, '=' → 27, '*' → 28, '-' → 29.
// Цифры кодируются через CHAR_TO_INDEX как 100..109 и рисуются из numberBitmaps.
// Строчные буквы не поддерживаются (CHAR_TO_INDEX вернёт 255 → символ пропускается).
const uint8_t charBitmaps[] PROGMEM = {
    B01010110, B11111010, B11010111, B01011100, B11110010, B01001110, 
    B11010110, B11011100, B11110011, B01001110, B11110011, B01001000, 
    B11110010, B01011110, B10110111, B11011010, B11101001, B00101110, 
    B11101001, B00101100, B10110111, B01011010, B10010010, B01001110, 
    B10111111, B11011010, B00011010, B11011010, B01010110, B11010100, 
    B11010111, B01001000, B01010110, B11010110, B11010111, B01011010, 
    B11110011, B10011110, B11101001, B00100100, B10110110, B11011110, 
    B10110110, B11010100, B10110111, B11111010, B10110101, B01011010, 
    B10110101, B00100100, B11100101, B01001110, B10001000, B10101000, 
    B00011100, B01110000, B00010101, B01010000, B00000011, B10000000
};

// Преобразует символ в индекс битмапа.
//  A–Z → 0..25 (charBitmaps)
//  0–9 → 100..109 (numberBitmaps через getNumBit)
//  '>' → 26, '=' → 27, '*' → 28, '-' → 29
//  всё остальное → 255 (не рисуется)
// Регистр не учитывается: 'a' → 255.
// по хорошему надо переписать для всех символов но тогда разрастется "charBitmaps" а я этого не хотел
uint8_t CHAR_TO_INDEX(char c) {
    return (c >= 'A' && c <= 'Z') ? (c - 'A') :
           (c >= '0' && c <= '9') ? (100 + (c - '0')) :
           (c == '>') ? 26 :
           (c == '=') ? 27 :
           (c == '*') ? 28 :
           (c == '-') ? 29 : 255;
}

// Читает бит из битмапа цифры.
// headerIndex — смещение в байтах в numberBitmaps (обычно num_s * 2).
// bitIndex — номер бита внутри цифры (0..14), MSB first.
uint8_t getNumBit(uint16_t headerIndex, uint8_t bitIndex) {
  uint16_t byteIndex = headerIndex + (bitIndex / 8);

  uint8_t bitPos = 7 - (bitIndex % 8); // MSB first
  return (pgm_read_byte(&numberBitmaps[byteIndex]) >> bitPos) & 1;
}

// Читает бит из битмапа символа.
// headerIndex — смещение в байтах в charBitmaps (обычно num_s * 2).
// bitIndex — номер бита (0..14), MSB first.
uint8_t getCharBit(uint16_t headerIndex, uint8_t bitIndex) {
  uint16_t byteIndex = headerIndex + (bitIndex / 8);

  uint8_t bitPos = 7 - (bitIndex % 8); // MSB first
  return (pgm_read_byte(&charBitmaps[byteIndex]) >> bitPos) & 1;
}

// Результат проверки столкновения.
//  side    — сторона столкновения (COLLISION_*);
//  depth   — глубина проникновения в пикселях (сколько «вытолкнуть» объект);
//  overlap — длина перекрытия по перпендикулярной оси (в пикселях).
struct CollisionResult {
    uint8_t side; 
    uint8_t depth;
    uint8_t overlap;   
};

// Базовый класс динамического объекта: двигается, имеет скорость,
// ускорение и трение. Наследник может добавить свои пол
//
// Поля:
//   sprite — индекс спрайта в spriteData (int8_t, отрицательные недопустимы);
//   st_x/st_y — координаты на предыдущем кадре (для определения стороны коллизии);
//   x/y — текущие координаты (пиксели мира);
//   sk_x/sk_y — скорость (пикселей за кадр);
//   usk_x/usk_y — ускорение (прибавляется к скорости);
//   trm_x/trm_y — трение (вычитается из |sk|);
//   nap_x/nap_y — направление (0 — вправо/вниз, 1 — влево/вверх; используется
//                 для отражения спрайта при рендере);
//   type — логический тип (0 — пустой, не обрабатывается);
//   stat — флаг «статичный» (в движке не используется, оставлен для совместимости);
//   layer — слой рендеринга (0.._LAYER-1);
//   grad — ориентация спрайта (GRAD_*).
class object_G{
  public:
    int8_t sprite=0;
    int16_t st_x=0;
    int16_t st_y=0;
    int16_t x=0;
    int16_t y=0;
    int16_t sk_x=0;
    int16_t sk_y=0;
    int16_t usk_x=0;
    int16_t usk_y=0;
    uint8_t trm_x=0;
    uint8_t trm_y=0;
    uint8_t nap_x=0;
    uint8_t nap_y=0;
    uint8_t type=0;
    uint8_t stat=0;
    uint8_t layer=0;
    uint8_t grad=0;
};

// Базовый класс статичного объекта: не двигается, но участвует в коллизиях
// (бонусы, триггеры). Отличается от object_G отсутствием полей скорости,
// ускорения и трения.
class object_S{
  public:
    uint8_t sprite=0;
    int16_t x=0;
    int16_t y=0;
    uint8_t nap_x=0;
    uint8_t nap_y=0;
    uint8_t type=0;
    uint8_t stat=0;
    uint8_t layer=0;
    uint8_t grad=0;
};

// Основной класс движка.
// Параметры шаблона:
//  _TYPE_DISPLAY     — тип дисплея;
//  _DISPLAY_WIDTH    — ширина экрана (пиксели);
//  _DISPLAY_HEYGHT   — высота экрана (пиксели; опечатка в имени сохранена);
//  _MAP_RES          — разрешение тайла карты (пиксели), по умолчанию 16;
//  _FRAME            — целевой FPS, по умолчанию 10;
//  _LAYER            — количество слоёв рендеринга, по умолчанию 1;
//  _COUNT_OBJ        — количество динамических объектов, по умолчанию 8;
//  _COUNT_OBJ_STAT   — количество статичных объектов, по умолчанию 8;
//  _AREA_COLL        — размер области коллизий в тайлах, по умолчанию 3;
//  _COUNT_BUTTON     — количество кнопок, по умолчанию 7;
//  _TYPE_OBJECT_G    — тип динамического объекта (по умолчанию object_G);
//  _TYPE_OBJECT_S    — тип статичного объекта (по умолчанию object_S);
//  _LENGTH_BUFFER_MAP — размер буфера карты (байт), по умолчанию 2048.
template <typename _TYPE_DISPLAY, uint8_t _DISPLAY_WIDTH, uint8_t _DISPLAY_HEIGHT,  uint8_t _MAP_RES=16, uint8_t _FRAME=10, uint8_t _LAYER=1, uint8_t _COUNT_OBJ=8, uint8_t _COUNT_OBJ_STAT=8, uint8_t _AREA_COLL=3, uint8_t _COUNT_BUTTON=7, typename _TYPE_OBJECT_G=object_G, typename _TYPE_OBJECT_S=object_S, uint16_t _LENGTH_BUFFER_MAP=2048>
class Dvij{
  private:
    // Таймер кадров (см. libraries/additional/timerMsec.h).
    timerMsec tm;

    // --- Данные карты ---
    const ObjectTypeData* objectTypeData;


    //const uint8_t* statObjectSprite;
    //const uint8_t* statObjectType;
    //const uint8_t* statObjectRender;
    // Буфер карты (распакованные идентификаторы типов). Значения:
    //   0       — пустой тайл;
    //   1..100  — статичный тайл (рисуется rs_map());
    //   >100    — динамический объект (создаётся new_object_map()). (ObjectTypeData.data=objectMap[n]-100)
    //   >200    — статический объект (создаётся new_object_map()). (ObjectTypeData.data=objectMap[n]-200)
    uint8_t objectMap[_LENGTH_BUFFER_MAP];

    // --- Данные спрайтов ---
    const SpriteData* spriteData; // массив описаний спрайтов

    //const uint8_t* spriteAni;
    //const uint8_t* spriteWidth;
    //const uint8_t* spriteHeight;
    //const uint16_t* spriteHeaders;
    //const uint8_t* spriteTransparency;
    
    const uint8_t* spriteBitmaps; // непрерывный массив битмапов

   // --- Данные меню ---
    const char** menu;  // массив строк меню
    uint8_t menu_x=0;   // X-координата меню на экране
    uint8_t menu_y=0;   // Y-координата меню на экране

    // Обновляет таймеры анимации. Три независимых таймера переключают кадры
    // с разной частотой:
    //   ani_timer2 — каждые 2 кадра (frames = 2);
    //   ani_timer3 — каждые 3 кадра (frames = 3);
    //   ani_timer4 — каждые 4 кадра (frames = 4).
    // Вызывается в начале каждого игрового кадра (rsFrame()).
    // Сделал такую схему на ранних этапах разработки для экономии места (изначально разработку вел для Ардуино нано) позже лень было переделывать))
    // Если кому не так важно место можно переработать для использования номера кадра анимации добвавив параметр в объект.
    void ani_sm(){
      ani_timer2++;
      ani_timer3++;
      ani_timer4++;
      if(ani_timer2>=2){
        ani_timer2=0;
      }
      if(ani_timer3>=3){
        ani_timer3=0;
      }
      if(ani_timer4>=4){
        ani_timer4=0;
      }
    };

    // Читает бит из битмапа спрайта.
    // headerIndex — ИНДЕКС спрайта в spriteData (не смещение!);
    // bitIndex — номер бита (0..width*height-1), MSB first.
    // Смещение начала битмапа берётся из spriteData[headerIndex].head.
    uint8_t getSpriteBit(uint16_t headerIndex, uint16_t bitIndex) {
      uint16_t startByte = pgm_read_word(&spriteData[headerIndex].head);
      uint16_t byteIndex = startByte + (bitIndex / 8);  // Замена деления на 8
      uint8_t bitPos = 7 - (bitIndex % 8);           // Замена модуля на битовую операцию

      return (pgm_read_byte(&spriteBitmaps[byteIndex]) >> bitPos) & 1;
    }


    // Проверяет коллизии динамических объектов с картой.
    // Для каждого активного объекта (type > 0) просматриваются тайлы в области
    // _AREA_COLL × _AREA_COLL вокруг объекта. Для тайлов с type > 0 вызывается
    // Collision_rs(); выбирается столкновение с максимальным overlap, и для него
    // вызывается Collision_map().
    //
    // Направление обхода тайлов зависит от знака скорости объекта: при sk_x >= 0
    // обход слева направо, иначе справа налево — чтобы объект сначала «наткнулся»
    //
    // repeat — если true, коллизия обрабатывается повторно (второй проход в
    // rsFrame()). Нужен для «выталкивания» объекта, если он упирается в несколько
    // тайлов (угол).
    void getCollMap(bool repeat=false){
      uint8_t sm_rs_cl=_AREA_COLL-2;
      for (uint8_t ObjM=0; ObjM<_COUNT_OBJ; ObjM++) {
        if(objects[ObjM].type>0){
          CollisionResult dataCollMap={COLLISION_NONE, 0, 0};
          //getYachColl(objects[ObjM].x, objects[ObjM].y);
          uint8_t obj_width=0;
          uint8_t obj_height=0;
          if(objects[ObjM].grad==GRAD_0 || objects[ObjM].grad==GRAD_180){
            obj_width=pgm_read_byte(&spriteData[objects[ObjM].sprite].width);
            obj_height=pgm_read_byte(&spriteData[objects[ObjM].sprite].height);
          }else{
            obj_width=pgm_read_byte(&spriteData[objects[ObjM].sprite].height);
            obj_height=pgm_read_byte(&spriteData[objects[ObjM].sprite].width);
          }

          uint8_t sch_x=_AREA_COLL+(obj_width-1)/_MAP_RES;
          uint8_t sch_y=_AREA_COLL+(obj_height-1)/_MAP_RES;

          int16_t m_x=objects[ObjM].x/_MAP_RES-sm_rs_cl;
          int16_t m_y=objects[ObjM].y/_MAP_RES-sm_rs_cl;

          uint8_t CollType=0;

          for (int8_t py=objects[ObjM].sk_y>=0?0:(sch_y-1); objects[ObjM].sk_y>=0?(py<sch_y):py>=0; objects[ObjM].sk_y>=0?py++:py--) {
            for (int8_t px=objects[ObjM].sk_x>=0?0:(sch_x-1); objects[ObjM].sk_x>=0?(px<sch_x):px>=0; objects[ObjM].sk_x>=0?px++:px--) {
          //for (uint8_t idYA=0; idYA<_AREA_COLL*_AREA_COLL; idYA++) {
              int16_t t_x=m_x+px;
              int16_t t_y=m_y+py;
              if(t_x>=0 and t_y>=0 and t_x<map_w and t_y<map_h){  
                uint8_t idObjectStat=objectMap[t_y*map_w+t_x];
                if(idObjectStat>0 && idObjectStat<100){
                  uint8_t map_obj_sprite=pgm_read_byte(&objectTypeData[(idObjectStat-1)].spriteId);
                  int16_t map_obj_x=t_x*_MAP_RES;
                  int16_t map_obj_y=t_y*_MAP_RES;
                  uint8_t map_obj_type=pgm_read_byte(&objectTypeData[(idObjectStat-1)].type);
                  uint8_t map_obj_render_data=pgm_read_byte(&objectTypeData[(idObjectStat-1)].render);


                  if(map_obj_type>0){
                    
                    CollisionResult dataColl = Collision_rs(
                                    objects[ObjM].x, objects[ObjM].y, objects[ObjM].st_x, objects[ObjM].st_y, 
                                    obj_width, obj_height,
                                    map_obj_x, map_obj_y, map_obj_x, map_obj_y, 
                                    pgm_read_byte(&spriteData[map_obj_sprite].width)*(getBitData(map_obj_render_data, 5, 3)+1), pgm_read_byte(&spriteData[map_obj_sprite].height)*(getBitData(map_obj_render_data, 2, 3)+1)
                                );

                    if(dataColl.side != COLLISION_NONE){
                      if(dataCollMap.overlap<dataColl.overlap){
                        dataCollMap=dataColl;
                        CollType=map_obj_type;
                      }
                    }
                    
                  }
                }
              }
            }
          }
          if(dataCollMap.side != COLLISION_NONE){
            //Collision(ObjM+1, 0, CollType, dataCollMap.side, dataCollMap.depth, repeat);
            Collision_map(&objects[ObjM], CollType, dataCollMap.side, dataCollMap.depth, repeat);
          }
        }
      }
    }

    // Проверяет коллизии динамических объектов между собой и со статичными.
    // Пары (ObjM, ObjS) перебираются с ObjS > ObjM, чтобы не проверять одну пару
    // дважды. При столкновении Collision_obj() вызывается ДВАЖДЫ: для ObjM со
    // стороной side и для ObjS с противоположной (side ^ 1) — чтобы оба объекта
    // отреагировали.
    // Также проверяются пары (ObjM, ObjST); для них вызывается Collision_stat()
    //
    // repeat — второй проход (см. getCollMap()).
    void getCollObj(bool repeat=false){
      for (uint8_t ObjM=0; ObjM<_COUNT_OBJ; ObjM++) {
        if(objects[ObjM].type>0){
          pre_cl_obj(&objects[ObjM]);
          uint8_t objM_width=0;
          uint8_t objM_height=0;
          if(objects[ObjM].grad==GRAD_0 || objects[ObjM].grad==GRAD_180){
            objM_width=pgm_read_byte(&spriteData[objects[ObjM].sprite].width);
            objM_height=pgm_read_byte(&spriteData[objects[ObjM].sprite].height);
          }else{
            objM_width=pgm_read_byte(&spriteData[objects[ObjM].sprite].height);
            objM_height=pgm_read_byte(&spriteData[objects[ObjM].sprite].width);
          }
          
          for (uint8_t ObjS=ObjM+1; ObjS<_COUNT_OBJ; ObjS++) {
            
            if(objects[ObjS].type>0){              

              uint8_t objS_width=0;
              uint8_t objS_height=0;
              if(objects[ObjS].grad==GRAD_0 || objects[ObjS].grad==GRAD_180){
                objS_width=pgm_read_byte(&spriteData[objects[ObjS].sprite].width);
                objS_height=pgm_read_byte(&spriteData[objects[ObjS].sprite].height);
              }else{
                objS_width=pgm_read_byte(&spriteData[objects[ObjS].sprite].height);
                objS_height=pgm_read_byte(&spriteData[objects[ObjS].sprite].width);
              }

              CollisionResult dataCollMS = Collision_rs(
                               objects[ObjM].x, objects[ObjM].y, objects[ObjM].st_x, objects[ObjM].st_y, objM_width, objM_height,
                               objects[ObjS].x, objects[ObjS].y, objects[ObjS].st_x, objects[ObjS].st_y, objS_width, objS_height
                           );
              

              if(dataCollMS.side != COLLISION_NONE){
                
                //Collision(ObjM+1, ObjS+1, objects[ObjS].type, dataCollMS.side, dataCollMS.depth, repeat, false, false);
                //Collision(ObjS+1, ObjM+1, objects[ObjM].type, dataCollMS.side^1, dataCollMS.depth, repeat, false, false);

                

                Collision_obj(&objects[ObjM], &objects[ObjS], dataCollMS.side, dataCollMS.depth, repeat);
                Collision_obj(&objects[ObjS], &objects[ObjM], dataCollMS.side^1, dataCollMS.depth, repeat);
              }
            }
          }
          for (uint8_t ObjST=0; ObjST<_COUNT_OBJ_STAT; ObjST++) {
            
            if(objects_stat[ObjST].type>0){

              uint8_t objST_width=0;
              uint8_t objST_height=0;
              if(objects_stat[ObjST].grad==GRAD_0 || objects_stat[ObjST].grad==GRAD_180){
                objST_width=pgm_read_byte(&spriteData[objects_stat[ObjST].sprite].width);
                objST_height=pgm_read_byte(&spriteData[objects_stat[ObjST].sprite].height);
              }else{
                objST_width=pgm_read_byte(&spriteData[objects_stat[ObjST].sprite].height);
                objST_height=pgm_read_byte(&spriteData[objects_stat[ObjST].sprite].width);
              }

              CollisionResult dataCollMS = Collision_rs(
                               objects[ObjM].x, objects[ObjM].y, objects[ObjM].st_x, objects[ObjM].st_y, objM_width, objM_height,
                               objects_stat[ObjST].x, objects_stat[ObjST].y, objects_stat[ObjST].x, objects_stat[ObjST].y, objST_width, objST_height
                           );
              

              if(dataCollMS.side != COLLISION_NONE){
                
                //Collision(ObjM+1, ObjST+1, objects_stat[ObjST].type, dataCollMS.side, dataCollMS.depth, repeat);
                //Collision(ObjST+1, ObjM+1, objects[ObjM].type, dataCollMS.side^1, dataCollMS.depth, repeat, true, false);

                Collision_stat(&objects[ObjM], &objects_stat[ObjST], dataCollMS.side, dataCollMS.depth, repeat);
                
              }
            }
          }
          pos_cl_obj(&objects[ObjM]);
        }
      }
    };

    
  public:
    bool InvertedDisplay=false; // инвертирован ли дисплей (см. Ivert())

    _TYPE_DISPLAY* display;     // указатель на дисплей (передаётся в init())

    uint32_t previousMillis=0;  // время предыдущего кадра (для расчёта FPS)
    uint32_t currentMillis=0;   // время текущего кадра

    // счетчики анимации (см. ani_sm())
    uint8_t ani_timer2=0;       // таймер анимации (2 кадра)
    uint8_t ani_timer3=0;       // таймер анимации (3 кадра)
    uint8_t ani_timer4=0;       // таймер анимации (4 кадра)

    // Режим рендеринга:
    //   0 — только меню (игра не запущена);
    //   1 — меню поверх игры (пауза);
    //   2 — только игра (меню не рисуется);
    //   3 — игра идёт, физика/коллизии работают, меню не рисуется
    //       (rejim_render >= 2 включает обновление физики в rsFrame()).
    uint8_t rejim_render=0;

    uint8_t regim=1; // режим работы (1 — обычный; зарезервировано)

    uint16_t map_w = 0;  // ширина карты (тайлы)
    uint16_t map_h = 0;  // высота карты (тайлы)
    int16_t  map_x = 0;  // смещение карты по X (пиксели) — позиция камеры
    int16_t  map_y = 0;  // смещение карты по Y

    uint8_t selected_menu = 0;  // индекс выбранного пункта меню (1..length_menu)
    uint8_t length_menu   = 0;  // количество пунктов меню
    uint8_t id_menu       = 0;  // идентификатор текущего меню (для pos_rs_el_menu)

    uint8_t pol_min = 0;  // минимальная загруженная полоса карты
    uint8_t pol_max = 0;  // максимальная загруженная полоса карты
    bool scroll_g = true; // true — горизонтальный скроллинг, false — вертикальный

    // ===== Инициализация =====
    // initGame() — вызывается из init() после инициализации дисплея и кнопок.
    // initObjectG/S(new_object, IdObject) — вызываются при создании объекта из
    //   карты (new_object_map()). Наследник может настроить объект (скорость,
    //   направление) и вставить его через insert_object_G/S().
    // setPinButton(index) — возвращает номер пина для кнопки (initButtons()).
    // ButtonPress/Release(index) — вызываются при нажатии/отпускании кнопки.

    // ===== Хуки движения (smesh) =====
    // pre_sm() — один раз до движения всех объектов.
    // pre_sm_obj(Object, &usk_x, &usk_y, &trm_x, &trm_y) — для каждого объекта
    //   перед расчётом движения; можно изменить ускорение и трение (по указателю).
    // pos_sm_obj(Object) — после расчёта движения объекта.

    // ===== Хуки коллизий =====
    // pre_cl() — один раз до всех коллизий.
    // pre_cl_obj(Object) — перед проверкой коллизий для объекта.
    // Collision_map(Object, type, side, depth, repeat) — столкновение с тайлом карты.
    // Collision_obj(ObjectM, ObjectS, side, depth, repeat) — столкновение двух
    //   динамических объектов.
    // Collision_stat(ObjectM, ObjectS, side, depth, repeat) — столкновение
    //   динамического объекта со статичным.
    // Collision_area_obj/stat(...) — столкновение с «зоной» (area), созданной
    //   через getCollArea().
    // pos_cl_obj(Object) — после проверки коллизий для объекта.

    // ===== Хуки рендера =====
    // pre_rs() — один раз до рендера всех слоёв.
    // pre_rs_obj(Object, &hidden) — перед рендером объекта; можно скрыть (*hidden = true).
    // pos_rs_obj(Object) — после рендера объекта.
    // pre_rs_obj_stat / pos_rs_obj_stat — то же для статичных объектов.
    // pos_rs(layer) — после рендера слоя (пользовательский рендер).
    // pos_rs_menu() — после рендера меню.
    // pos_rs_all() — после всего рендера (последний хук перед update()).
    // pos_rs_el_menu(id_el, x_el, y_el, len_el) — для дополнительных элементов
    //   меню (например, «ON/OFF» рядом с пунктом).
    virtual void initGame() = 0;
    virtual void initObjectG(_TYPE_OBJECT_G new_object, uint8_t IdObject) = 0;
    virtual void initObjectS(_TYPE_OBJECT_S new_object, uint8_t IdObject) = 0;
    virtual int8_t setPinButton(uint8_t indexButton) = 0;
    virtual void ButtonPress(uint8_t indexButton) = 0;
    virtual void ButtonRelease(uint8_t indexButton) = 0;
    virtual void pre_sm() = 0;
    virtual void pre_sm_obj(_TYPE_OBJECT_G* Object, int8_t* rs_usk_x, int8_t* rs_usk_y, int8_t* rs_trm_x, int8_t* rs_trm_y) = 0;
    virtual void pos_sm_obj(_TYPE_OBJECT_G* Object) = 0;
    virtual void pre_cl() = 0;
    virtual void pre_cl_obj(_TYPE_OBJECT_G* Object) = 0;
    virtual void Collision_map(_TYPE_OBJECT_G* ObjectM, uint8_t type, uint8_t side, uint8_t depth, bool repeat=false) = 0;
    virtual void Collision_obj(_TYPE_OBJECT_G* ObjectM, _TYPE_OBJECT_G* ObjectS, uint8_t side, uint8_t depth, bool repeat=false) = 0;
    virtual void Collision_stat(_TYPE_OBJECT_G* ObjectM, _TYPE_OBJECT_S* ObjectS, uint8_t side, uint8_t depth, bool repeat=false) = 0;
    virtual void Collision_area_obj(uint8_t arae_type, uint16_t arae_data, _TYPE_OBJECT_G* ObjectS, uint8_t side, uint8_t depth, int16_t arae_x, int16_t arae_y, uint8_t area_width, uint8_t area_height) = 0;
    virtual void Collision_area_stat(uint8_t arae_type, uint16_t arae_data, _TYPE_OBJECT_S* ObjectS, uint8_t side, uint8_t depth, int16_t arae_x, int16_t arae_y, uint8_t area_width, uint8_t area_height) = 0;
    virtual void pos_cl_obj(_TYPE_OBJECT_G* Object) = 0;
    virtual void pre_rs() = 0;
    virtual void pre_rs_obj(_TYPE_OBJECT_G* Object, bool* hidden) = 0;
    virtual void pos_rs_obj(_TYPE_OBJECT_G* Object) = 0;
    virtual void pre_rs_obj_stat(_TYPE_OBJECT_S* Object, bool* hidden) = 0;
    virtual void pos_rs_obj_stat(_TYPE_OBJECT_S* Object) = 0;
    virtual void pos_rs(uint8_t layer=0) = 0;
    virtual void pos_rs_menu() = 0;
    virtual void pos_rs_all() = 0;
    virtual void pos_rs_el_menu(uint8_t id_el, uint8_t x_el, uint8_t y_el, uint8_t len_el) = 0;

    _TYPE_OBJECT_G objects[_COUNT_OBJ];
    _TYPE_OBJECT_S objects_stat[_COUNT_OBJ_STAT];
    GButton buttons[_COUNT_BUTTON];


    // Инициализирует движок: сохраняет дисплей, настраивает таймер кадров
    // (1000/_FRAME мс), инициализирует кнопки, вызывает display->begin(),
    // устанавливает инверсию, вызывает initGame().
    // После init() игра не запускается — нужно выставить rejim_render и вызвать
    // tick()/rsFrame() в цикле.
    void init(_TYPE_DISPLAY* _display){
      display=_display;
      tm.set(1000/_FRAME);
      initButtons();
      display->begin();
      display->setInverted(InvertedDisplay);
      initGame();
    };

    // Переключает инверсию дисплея.
    void Ivert(){
      InvertedDisplay=!InvertedDisplay;
      display->setInverted(InvertedDisplay);
    }

    // Сбрасывает динамический объект в состояние по умолчанию.
    void reset_object(uint8_t id){
        objects[id] = _TYPE_OBJECT_G(); // Создаем новый объект и присваиваем
    }

    // Сбрасывает статичный объект в состояние по умолчанию.
    void reset_object_stat(uint8_t id){
        objects_stat[id] = _TYPE_OBJECT_S(); // Создаем новый объект и присваиваем
    }

    // Вставляет динамический объект в первый свободный слот. Если свободных
    // слотов нет — ищет объект, наиболее удалённый от камеры (по оси скроллинга),
    // и заменяет его. Так слоты переиспользуются для объектов, ушедших за экран.
    // count_reserv — количество зарезервированных слотов с начала массива
    // (по умолчанию 1 — слот 0 зарезервирован, например, под игрока).
    // Возвращает индекс вставленного объекта или 255, если вставка не удалась.
    uint8_t insert_object_G(_TYPE_OBJECT_G new_object, uint8_t count_reserv=1){
      uint8_t id_re=255;
      int16_t rs_ob=0;
      int16_t rs_mx=0;
      for (uint8_t ObjG=count_reserv; ObjG<_COUNT_OBJ; ObjG++) {
        if(objects[ObjG].type==0){
          id_re=ObjG;
          break;
        }
        if(scroll_g){
          rs_mx=max(objects[ObjG].x-(map_x+_DISPLAY_WIDTH), map_x-objects[ObjG].x);
        }else{
          rs_mx=max(objects[ObjG].y-(map_y+_DISPLAY_HEIGHT), map_y-objects[ObjG].y);
        }
        if(rs_ob<=rs_mx){
          rs_ob=rs_mx;
          id_re=ObjG;
        }
      }
      if(id_re<_COUNT_OBJ){
        objects[id_re]=new_object;
      }
      return id_re;
    }

    // То же для статичных объектов. Резервирования слотов нет — поиск с индекса 0.
    uint8_t insert_object_S(_TYPE_OBJECT_S new_object){
      uint8_t id_re=255;
      int16_t rs_ob=0;
      int16_t rs_mx=0;
      for (uint8_t ObjS=0; ObjS<_COUNT_OBJ_STAT; ObjS++) {
        if(objects_stat[ObjS].type==0){
          id_re=ObjS;
          break;
        }
        if(scroll_g){
          rs_mx=max(objects_stat[ObjS].x-(map_x+_DISPLAY_WIDTH), map_x-objects_stat[ObjS].x);
        }else{
          rs_mx=max(objects_stat[ObjS].y-(map_y+_DISPLAY_HEIGHT), map_y-objects_stat[ObjS].y);
        }
        if(rs_ob<=rs_mx){
          rs_ob=rs_mx;
          id_re=ObjS;
        }
      }
      if(id_re<_COUNT_OBJ_STAT){
        objects_stat[id_re]=new_object;
      }
      return id_re;
    }


    // Устанавливает меню.
    //  _menu        — массив строк меню (например, {"START","OPTIONS"});
    //  _length_menu — количество пунктов;
    //  _id_menu     — идентификатор меню (для pos_rs_el_menu());
    //  _menu_x/_menu_y — координаты меню на экране.
    void set_data_menu(const char** _menu, uint8_t _length_menu, uint8_t _id_menu, uint8_t _menu_x=0, uint8_t _menu_y=0){
      menu=_menu;
      length_menu=_length_menu;
      id_menu=_id_menu;
      menu_x=_menu_x;
      menu_y=_menu_y;
    }

    // Загружает карту из PROGMEM без распаковки.
    // Если _map_w*_map_h > _LENGTH_BUFFER_MAP, лишние тайлы игнорируются.
    void load_map(const uint8_t* _objectMap, uint16_t _map_w, uint16_t _map_h){
      uint16_t length_map=_map_w*_map_h;
      for(uint16_t ya=0; ya<length_map && ya<_LENGTH_BUFFER_MAP; ya++){
        objectMap[ya]=pgm_read_byte(&_objectMap[ya]);
      }
    };

    // Распаковывает сжатую карту (RLE) из PROGMEM.
    // Формат: пары байт (id_obj, id_rep): id_obj — идентификатор тайла,
    // id_rep — количество повторений. Пример: 4,1, 0,33, 3,1 — тайл 4 один раз,
    // тайл 0 33 раза, тайл 3 один раз.
    void unzip_map(const uint8_t* _objectMap, uint16_t _map_w, uint16_t _map_h){
      uint16_t length_map=_map_w*_map_h;
      uint16_t ya=0;
      uint8_t id_obj=0;
      uint8_t id_rep=0;
      for(uint16_t pack=0; ya<length_map && ya<_LENGTH_BUFFER_MAP; pack+=2){
        id_obj=pgm_read_byte(&_objectMap[pack]);
        id_rep=pgm_read_byte(&_objectMap[pack+1]);
        for(uint16_t sch=0; sch<id_rep; sch++){
          objectMap[ya]=id_obj;
          ya++;
        }
      }
    }

    // Устанавливает карту (с распаковкой или без).
    // После установки все объекты сбрасываются (reset_object()), а
    // pol_min/pol_max инициализируются начальной позицией камеры.
    void set_data_map(const uint8_t* _objectMap, uint16_t _map_w, uint16_t _map_h, bool zip=false, uint16_t _map_x=0, uint16_t _map_y=0){
      if(zip){
        unzip_map(_objectMap, _map_w, _map_h);
      }else{
        load_map(_objectMap, _map_w, _map_h);
      }
      
      map_w=_map_w;
      map_h=_map_h;
      map_x=_map_x;
      map_y=_map_y;

      if(scroll_g){
        pol_max=_map_x;
        pol_min=_map_x;
      }else{
        pol_max=_map_y;
        pol_min=_map_y;
      }
      for (uint8_t ObjG=0; ObjG<_COUNT_OBJ; ObjG++) {
        reset_object(ObjG);
      }
      for (uint8_t ObjS=0; ObjS<_COUNT_OBJ_STAT; ObjS++) {
        reset_object_stat(ObjS);
      }
    }

    // Устанавливает данные спрайтов и типов объектов.
    void set_data_bitmap(const ObjectTypeData* _objectTypeData, const SpriteData* _spriteData, const uint8_t* _spriteBitmaps){

      spriteBitmaps=_spriteBitmaps;

      objectTypeData=_objectTypeData;
      spriteData=_spriteData;
    }

    // Инициализирует кнопки: для каждой вызывает setPinButton(index) (виртуальный
    // метод наследника) и создаёт GButton с подтяжкой к питанию (HIGH_PULL).
    void initButtons(){
      for (uint8_t indexButton=0; indexButton<_COUNT_BUTTON; indexButton++) {
        buttons[indexButton]=GButton(setPinButton(indexButton), HIGH_PULL);
      }
    };

    // Главный тик движка. Вызывается в loop().
    // Порядок: tm.tick → tickButtons → ButtonsIsPress → ButtonsIsRelease →
    // если tm.isRun() — rsFrame(). tm.isRun() возвращает true один раз за период
    // 1000/_FRAME мс, поэтому rsFrame() вызывается с частотой _FRAME FPS.
    void tick() {
      tm.tick();
      tickButtons();
      ButtonsIsPress();
      ButtonsIsRelease();
      if(tm.isRun()){
        currentMillis=millis();
        //data[1]=uint16_t(1000/(currentMillis-previousMillis));
        previousMillis=currentMillis;
        rsFrame();
      }
    };

    // Отрисовывает один кадр.
    // 1. Если rejim_render >= 2 — обновление физики, коллизий, догрузка объектов.
    // 2. pre_rs() — пользовательский хук до рендера.
    // 3. display->clear() — очистка буфера.
    // 4. Если rejim_render > 0 — рендер слоёв (rs_global + pos_rs).
    // 5. Если rejim_render <= 2 — рендер меню (rs_menu + pos_rs_menu).
    // 6. pos_rs_all() — пользовательский рендер после всего.
    // 7. display->update() — вывод буфера на дисплей.
    //
    // getCollMap() вызывается ДВАЖДЫ: repeat=false, затем repeat=true —
    //          для «выталкивания» объекта из угла.
    void rsFrame(){
      if(rejim_render>=2){
        ani_sm();
        pre_sm();
        smesh();
        pre_cl();
        getCollMap();
        getCollMap(true);
        getCollObj();
        load_object();
      }
      pre_rs();
      display->clear();
      if(rejim_render>0){
        for(uint8_t layer=0; layer<_LAYER; layer++){
          rs_global(layer);
          pos_rs(layer);
        }
      }
      if(rejim_render<=2){
        rs_menu();
        pos_rs_menu();
      }
      pos_rs_all();
      display->update();
    };

    // Опрашивает все кнопки (вызывает tick() у каждой).
    void tickButtons(){
      for (uint8_t indexButton=0; indexButton<_COUNT_BUTTON; indexButton++) {
        buttons[indexButton].tick();
      }
    };

    // Обрабатывает нажатия кнопок: для каждой, у которой isPress() == true,
    // вызывает ButtonPress(index) (виртуальный метод наследника).
    void ButtonsIsPress(){
      for (uint8_t indexButton=0; indexButton<_COUNT_BUTTON; indexButton++) {
        if(buttons[indexButton].isPress()){
          ButtonPress(indexButton);
        }
      }
    };

    // Обрабатывает отпускания кнопок.
    void ButtonsIsRelease(){
      for (uint8_t indexButton=0; indexButton<_COUNT_BUTTON; indexButton++) {
        if(buttons[indexButton].isRelease()){
          ButtonRelease(indexButton);
        }
      }
    };

    // Обновляет движение всех динамических объектов.
    // Для каждого активного объекта (type > 0):
    //  1. сохраняет st_x/st_y (координаты на предыдущем кадре);
    //  2. вызывает pre_sm_obj() — наследник может изменить ускорение/трение;
    //  3. применяет ускорение (sk += usk);
    //  4. применяет трение (вычитает из |sk|);
    //  5. прибавляет скорость к координате (x += sk);
    //  6. вызывает pos_sm_obj() — наследник может сделать что-то после движения.
    //
    // Трение применяется только если скорость ненулевая (иначе объект «дёргался»
    // бы вокруг нуля).
    void smesh(){
      int8_t rs_usk_x=0;
      int8_t rs_usk_y=0;
      int8_t rs_trm_x=0;
      int8_t rs_trm_y=0;
      for (uint8_t ObjM=0; ObjM<_COUNT_OBJ; ObjM++) {
        if(objects[ObjM].type>0){
          
          rs_usk_x=objects[ObjM].usk_x;
          rs_usk_y=objects[ObjM].usk_y;
          rs_trm_x=objects[ObjM].trm_x;
          rs_trm_y=objects[ObjM].trm_y;

          pre_sm_obj(&objects[ObjM], &rs_usk_x, &rs_usk_y, &rs_trm_x, &rs_trm_y);

          objects[ObjM].st_x=objects[ObjM].x;
          objects[ObjM].st_y=objects[ObjM].y;

          //расчет движения по оси x
          objects[ObjM].sk_x+=rs_usk_x;
          if(objects[ObjM].sk_x>0){
            objects[ObjM].sk_x-=rs_trm_x;
          }else if(objects[ObjM].sk_x<0){
            objects[ObjM].sk_x+=rs_trm_x;
          }
          objects[ObjM].x+=objects[ObjM].sk_x;

          //расчет движения по оси y
          objects[ObjM].sk_y+=rs_usk_y;
          if(objects[ObjM].sk_y>0){
            objects[ObjM].sk_y-=rs_trm_y;
          }else if(objects[ObjM].sk_y<0){
            objects[ObjM].sk_y+=rs_trm_y;
          }
          objects[ObjM].y+=objects[ObjM].sk_y;

          pos_sm_obj(&objects[ObjM]);
        }
      }
    };

    // Создаёт объект из тайла карты (если тайл динамический).
    // Тайлы > 100 считаются динамическими:
    //   101..200 — динамический объект (initObjectG());
    //   201..255 — статичный объект (initObjectS()).
    // Идентификатор типа объекта — idObject - 100 (для 101..200) или
    // idObject - 200 (для 201..255). По нему берутся spriteId, type, layer
    // из objectTypeData.
    // Вызывается из load_object_GO()/load_object_VE() при скроллинге.
    void new_object_map(uint8_t x_kr, uint8_t y_kr){
      uint8_t idObject = objectMap[y_kr * map_w + x_kr];
      
      if(idObject>100){
        uint8_t idObject_rs=idObject>200?idObject-200:idObject-100;
        bool stat=idObject>200?true:false;
        uint8_t sprite = pgm_read_byte(&objectTypeData[(idObject_rs - 1)].spriteId);
        uint8_t render_data = pgm_read_byte(&objectTypeData[(idObject_rs - 1)].render);
        uint8_t layer = getBitData(render_data, 0, 2);
        uint8_t type = pgm_read_byte(&objectTypeData[(idObject_rs-1)].type);
        if(stat){
          _TYPE_OBJECT_S obj_n_s=_TYPE_OBJECT_S();
          obj_n_s.x=x_kr*_MAP_RES;
          obj_n_s.y=y_kr*_MAP_RES;
          obj_n_s.sprite=sprite;
          obj_n_s.layer=layer;
          obj_n_s.type=type;
          initObjectS(obj_n_s, idObject_rs);
        }else{
          _TYPE_OBJECT_G obj_n_g=_TYPE_OBJECT_G();
          obj_n_g.x=x_kr*_MAP_RES;
          obj_n_g.y=y_kr*_MAP_RES;
          obj_n_g.sprite=sprite;
          obj_n_g.layer=layer;
          obj_n_g.type=type;
          initObjectG(obj_n_g, idObject_rs);
        }
      }
    };

    // Догружает объекты из карты при скроллинге: load_object_GO() (горизонтальный)
    // или load_object_VE() (вертикальный) в зависимости от scroll_g.
    void load_object(){
      if(scroll_g){
        load_object_GO();
      }else{
        load_object_VE();
      }
    };
    

    void load_object_GO(){
      int16_t rasch_max=(map_x+_DISPLAY_WIDTH)/_MAP_RES+2;
      int16_t rasch_min=map_x/_MAP_RES-2;
      for(int16_t prs_max = pol_max+1; prs_max <= rasch_max; prs_max++){
        if(prs_max>=0 && prs_max<map_w){
          for(int16_t map_rs_y = 0; map_rs_y < map_h; map_rs_y++) {
            new_object_map(prs_max, map_rs_y);
          }
          pol_max=prs_max;
        }
      }
      for(int16_t prs_min = pol_min; prs_min > rasch_min; prs_min--){
        if(prs_min>=0 && prs_min<map_w){
          for(int16_t map_rs_y = 0; map_rs_y < map_h; map_rs_y++) {
            new_object_map(prs_min, map_rs_y);
          }
          pol_min=prs_min;
        }
      }
    };

    // Догружает объекты при вертикальном скроллинге. Аналогично load_object_GO(),
    // но сканирует строки карты.
    void load_object_VE(){
      int16_t rasch_max=(map_y+_DISPLAY_HEIGHT)/_MAP_RES+2;
      int16_t rasch_min=map_y/_MAP_RES-2;
      for(int16_t prs_max = pol_max+1; prs_max <= rasch_max; prs_max++){
        if(prs_max>=0 && prs_max<map_h){
          for(int16_t map_rs_x = 0; map_rs_x < map_w; map_rs_x++) {
            new_object_map(map_rs_x, prs_max);
          }
          pol_max=prs_max;
        }
      }
      for(int16_t prs_min = pol_min; prs_min > rasch_min; prs_min--){
        if(prs_min>=0 && prs_min<map_h){
          for(int16_t map_rs_x = 0; map_rs_x < map_w; map_rs_x++) {
            new_object_map(map_rs_x, prs_min);
          }
          pol_min=prs_min;
        }
      }
    };

    // Рисует меню. Для каждого пункта:
    //  - если пункт выбран (str_menu + 1 == selected_menu) — рисует "=>" слева;
    //  - рисует текст пункта (инвертированным);
    //  - вызывает pos_rs_el_menu() — наследник может дорисовать элемент
    //    (например, "ON/OFF").
    void rs_menu() {

      for(uint8_t str_menu = 0; str_menu < length_menu; str_menu++){
        const char* str_data=menu[str_menu];
        uint8_t x_el=menu_x+10;
        uint8_t y_el=str_menu*10+menu_y;
        if(str_menu+1==selected_menu){
          rs_string("=>", menu_x, y_el, true);
        }
        uint8_t len_el=rs_string(str_data, x_el, y_el, true);
        pos_rs_el_menu(str_menu+1, x_el, y_el, len_el);
      }
    };

    // Рисует один слой: карту + объекты этого слоя.
    // Рендер выполняется только если regim == 1 (обычный режим).
    // Для каждого объекта проверяется:
    //  - слой совпадает (layer != layer → пропуск);
    //  - объект активен (type != 0);
    //  - pre_rs_obj() не скрыл объект;
    //  - объект попадает в видимую область экрана (отсечение).
    void rs_global(uint8_t layer=0) {
    if(regim == 1) {
            rs_map(layer);
            
            
            int16_t screen_left = map_x;
            int16_t screen_right = map_x + _DISPLAY_WIDTH - 1;
            int16_t screen_top = map_y;
            int16_t screen_bottom = screen_top + _DISPLAY_HEIGHT - 1;

            for(uint8_t ObjM = 0; ObjM < _COUNT_OBJ; ObjM++) { 


              if(objects[ObjM].layer!=layer)continue;
              if(objects[ObjM].type == 0)continue;

              bool hidden=false;

              pre_rs_obj(&objects[ObjM], &hidden);

              if(hidden)continue;

              uint8_t sw = pgm_read_byte(&spriteData[objects[ObjM].sprite].width);
              uint8_t sh = pgm_read_byte(&spriteData[objects[ObjM].sprite].height);

              if(objects[ObjM].x + sw < screen_left || 
                objects[ObjM].x > screen_right ||
                objects[ObjM].y + sh < screen_top || 
                objects[ObjM].y > screen_bottom) {
                  continue; // Объект не виден
              }
              rs_sprite(objects[ObjM].sprite, 
                      objects[ObjM].x, 
                      objects[ObjM].y,
                      false, 
                      objects[ObjM].nap_y, 
                      objects[ObjM].nap_x,
                      objects[ObjM].grad);

              pos_rs_obj(&objects[ObjM]);
            }

            for(uint8_t ObjS = 0; ObjS < _COUNT_OBJ_STAT; ObjS++) {
                if(objects_stat[ObjS].layer!=layer)continue;
                if(objects_stat[ObjS].type == 0)continue;

                bool hidden=false;

                pre_rs_obj_stat(&objects_stat[ObjS], &hidden);

                if(hidden)continue;

                uint8_t sw = pgm_read_byte(&spriteData[objects_stat[ObjS].sprite].width);
                uint8_t sh = pgm_read_byte(&spriteData[objects_stat[ObjS].sprite].height);

                if(objects_stat[ObjS].x + sw < screen_left || 
                  objects_stat[ObjS].x > screen_right ||
                  objects_stat[ObjS].y + sh < screen_top || 
                  objects_stat[ObjS].y > screen_bottom) {
                    continue; // Объект не виден
                }
                rs_sprite(objects_stat[ObjS].sprite, 
                        objects_stat[ObjS].x, 
                        objects_stat[ObjS].y,
                        false, 
                        objects_stat[ObjS].nap_y, 
                        objects_stat[ObjS].nap_x,
                        objects_stat[ObjS].grad);

                pos_rs_obj_stat(&objects_stat[ObjS]);
            }
        }
    };

    // Рисует тайлы карты для указанного слоя.
    // Вычисляет диапазон видимых тайлов (с запасом _AREA_COLL - 2), ограничивает
    // его границами карты и для каждого статичного тайла (idObject <= 100) с
    // совпадающим слоем рисует спрайт с учётом repeat_x/repeat_y из поля render.
    void rs_map(uint8_t layer=0) {
        uint8_t sm_rs=_AREA_COLL-2;
        // Предварительный расчет границ
        int16_t start_y = (map_y / _MAP_RES) - sm_rs;
        int16_t end_y = (map_y + _DISPLAY_HEIGHT - 1) / _MAP_RES+1;
        int16_t start_x = (map_x / _MAP_RES) - sm_rs;
        int16_t end_x = (map_x + _DISPLAY_WIDTH - 1) / _MAP_RES+1;
        


        // Ограничение границ
        start_y = max(start_y, 0);
        start_x = max(start_x, 0);
        end_y = min(end_y, map_h);
        end_x = min(end_x, map_w);
        
        for(int16_t map_rs_y = start_y; map_rs_y < end_y; map_rs_y++) {
            int16_t tile_y = map_rs_y * _MAP_RES;
            
            for(int16_t map_rs_x = start_x; map_rs_x < end_x; map_rs_x++) {
                uint8_t idObject = objectMap[map_rs_y * map_w + map_rs_x];
                if(idObject<=100){
                  if(idObject > 0) {
                      uint8_t render_data = pgm_read_byte(&objectTypeData[(idObject - 1)].render);
                      if(getBitData(render_data, 0, 2)!=layer)continue;
                      rs_sprite(pgm_read_byte(&objectTypeData[(idObject - 1)].spriteId), map_rs_x * _MAP_RES, tile_y, false, false, false, 0, true, 
                          getBitData(render_data, 5, 3), getBitData(render_data, 2, 3));
                  }
                }
            }
        }
    };

    // Рисует спрайт.
    //  num_s    — индекс спрайта в spriteData;
    //  x, y     — координаты в мире (пиксели);
    //  invert   — true: инвертировать пиксели (вместо установки);
    //  ver      — true: отразить по вертикали;
    //  hor      — true: отразить по горизонтали;
    //  grad     — ориентация (GRAD_*). 90°/270° реализованы как поворот + отражение;
    //  map      — true: координаты в мире (вычитать map_x/map_y), false: экранные;
    //  repeat_x — количество повторов по X (0 — без повтора);
    //  repeat_y — количество повторов по Y.
    //
    // Анимация: если spriteData[num_s].frames < 5, выбирается кадр через ani_lut
    // (0 — без анимации, 2/3/4 — таймеры). Кадр прибавляется к индексу спрайта
    // (sprite_idx = num_s + an). Поэтому спрайты с анимацией должны идти в массиве
    // ПОДРЯД: spriteData[num_s] — первый кадр, spriteData[num_s + 1] — второй и т.д.
    void rs_sprite(uint8_t num_s, int16_t x, int16_t y, bool invert=false, bool ver=false, bool hor=false, uint8_t grad=0, bool map=true, uint8_t repeat_x=0, uint8_t repeat_y=0) {
    // Оптимизация анимации через lookup table
        uint8_t ani_lut[] = {0, 0, ani_timer2, ani_timer3, ani_timer4};
        uint8_t an = (pgm_read_byte(&spriteData[num_s].frames) < 5) ? ani_lut[pgm_read_byte(&spriteData[num_s].frames)] : 0;
        
        uint8_t sprite_idx = num_s + an;
        uint8_t sw = pgm_read_byte(&spriteData[sprite_idx].width);
        uint8_t sh = pgm_read_byte(&spriteData[sprite_idx].height);
        bool transparency = pgm_read_byte(&spriteData[sprite_idx].transparency);
        
        // Предварительный расчет смещений
        int16_t draw_x = x - (map ? map_x : 0);
        int16_t draw_y = y - (map ? map_y : 0);
        
        bool rot=false;
        if(grad==GRAD_90){
          rot=true;
          ver=!ver;
        }else if(grad==GRAD_180){
          ver=!ver;
          hor=!hor;
        }else if(grad==GRAD_270){
          rot=true;
          hor=!hor;
        }

        int16_t pixel_x=0;
        int16_t pixel_y=0;

        for(uint8_t iter_row=0; iter_row<=repeat_y; iter_row++){
          uint8_t shift_row=sh*iter_row;
          for(uint8_t pix_row = 0; pix_row < sh; pix_row++) {
            for(uint8_t iter_col=0; iter_col<=repeat_x; iter_col++){
              uint8_t shift_col=sw*iter_col;
              for(uint8_t pix_col = 0; pix_col < sw; pix_col++) {
                uint8_t fild=0;
                if(pgm_read_byte(&spriteData[sprite_idx].transparency)){
                  if(!getSpriteBit(sprite_idx, (sw * pix_row + pix_col)*2)) continue;
                  fild=getSpriteBit(sprite_idx, (sw * pix_row + pix_col)*2+1);
                }else{
                  fild=getSpriteBit(sprite_idx, sw * pix_row + pix_col);
                }

                
                int16_t pixel_draw_col=hor?(sw - pix_col - 1):pix_col;
                int16_t pixel_draw_row=ver?(sh - pix_row - 1):pix_row;
                if(rot){
                  pixel_y=draw_y+pixel_draw_col+shift_col;
                  pixel_x=draw_x+pixel_draw_row+shift_row;
                }else{
                  pixel_x=draw_x+pixel_draw_col+shift_col;
                  pixel_y=draw_y+pixel_draw_row+shift_row;
                }
                
                if(invert and fild) display->invertPixel(pixel_x, pixel_y);
                else display->setPixel(pixel_x, pixel_y, fild);
              }
            }
          }
        }
        // Оптимизация циклов
        
    };

    // Рисует строку.
    // Каждый символ — 3×5 пикселей + 1 пиксель отступа = 4 пикселя по X.
    // Высота строки — 7 пикселей (5 + 2 отступа). Перед отрисовкой заливается
    // прямоугольник (x-1, y-1, numC*4+2, 9) инверсией (если invert) или фоном.
    // Возвращает количество символов.
    //
    // Поддерживаются A–Z, 0–9, '>', '=', '*', '-';
    // остальные (включая строчные) пропускаются (см. CHAR_TO_INDEX()).
    uint8_t rs_string(const char* str_data, int16_t x, int16_t y, bool invert=false, bool map=false){
      uint8_t numC=0;
      while (str_data[numC] != '\0') {
          numC++;
      }
      display->fillArea(x-1, y-1, numC*4+2, 9, invert);
      numC=0;
      uint8_t num_s=255;
      while (str_data[numC] != '\0') {
        num_s=CHAR_TO_INDEX(str_data[numC]);
        if(num_s<30){
          rs_char(num_s, x+(numC*4)+1, y+1, invert, false, false, map);
        }else if(num_s>=100 && num_s<110){
          rs_number(num_s-100, x+(numC*4)+1, y+1, invert, false, false, map);
        }
        numC++;
      }
      return numC;
    };

    // Рисует число (десятичные цифры).
    // Число разбивается на цифры (в обратном порядке), затем рисуется слева направо.
    void rs_numbers(uint16_t num, int16_t x, int16_t y, bool invert=false, bool map=false){
      uint16_t numM=num;
      uint8_t numC=0;
      uint8_t numMass[8];
      if(numM==0){
        numMass[0]=0;
        numC=1;
      }else{
        while(numM!=0){
          numMass[numC]=numM%10;
          numM/=10;
          numC++;
        }
      }
      display->fillArea(x, y, numC*4+1, 7, invert);
      for (int8_t numP = 0 ; numP < numC; numP++) {
        rs_number(numMass[numP], x+((numC-numP-1)*4)+1, y+1, invert, false, false, map);
      }
    };

    // Рисует одну цифру (3×5 пикселей).
    // num_s — номер цифры (0..9). Битмап берётся из numberBitmaps
    void rs_number(uint8_t num_s, int16_t x, int16_t y, bool invert=false, bool ver=false, bool hor=false, bool map=false){

      uint8_t sw = 3;
      uint8_t sh = 5;  

      for (uint8_t ys = 0 ; ys < sh; ys++) {
        for (uint8_t xs = 0; xs < sw; xs++) {
          uint8_t yt=ys;
          uint8_t xt=xs;
          if(ver){yt=sh-ys-1;}
          if(hor){xt=sw-xs-1;}
          if(invert){
            if(getNumBit((num_s*2), sw*ys+xs))display->invertPixel(x+xt-(map ? map_x : 0), y+yt-(map ? map_y : 0));
          }else{
            display->setPixel(x+xt-(map ? map_x : 0), y+yt-(map ? map_y : 0), getNumBit((num_s*2), sw*ys+xs));
          }
        }
      }
    };

    // Рисует один символ (3×5 пикселей).
    // num_s — номер символа (0..29, см. CHAR_TO_INDEX()).
    void rs_char(uint8_t num_s, int16_t x, int16_t y, bool invert=false, bool ver=false, bool hor=false, bool map=false){

      uint8_t sw = 3;
      uint8_t sh = 5;  

      for (uint8_t ys = 0 ; ys < sh; ys++) {
        for (uint8_t xs = 0; xs < sw; xs++) {
          uint8_t yt=ys;
          uint8_t xt=xs;
          if(ver){yt=sh-ys-1;}
          if(hor){xt=sw-xs-1;}
          if(invert){
            if(getCharBit((num_s*2), sw*ys+xs))display->invertPixel(x+xt-(map ? map_x : 0), y+yt-(map ? map_y : 0));
          }else{
            display->setPixel(x+xt-(map ? map_x : 0), y+yt-(map ? map_y : 0), getCharBit((num_s*2), sw*ys+xs));
          }
        }
      }
    };
    

    // Проверяет коллизии «зоны» (area) с объектами.
    // Зона — прямоугольник, не привязанный к карте и не имеющий спрайта.
    // Используется для триггеров. При пересечении с объектом вызывается
    // Collision_area_obj() или Collision_area_stat().
    //
    //  area_x, area_y         — координаты зоны;
    //  area_width, area_height — размеры зоны;
    //  area_type              — тип зоны (передаётся в коллизию);
    //  area_data              — данные зоны (передаются в коллизию);
    //  area_grad              — ориентация (если 90°/270° — ширина и высота меняются местами);
    //  area_st_x, area_st_y   — предыдущие координаты зоны (для определения
    //                           направления столкновения). По умолчанию -32768 —
    //                           «не задано», тогда используется текущая позиция.
    //
    // Зона проверяется против всех динамических (objects[]) и статичных
    // (objects_stat[]) объектов.
    void getCollArea(int16_t area_x, int16_t area_y, uint8_t area_width, uint8_t area_height, uint8_t area_type, uint8_t area_data=0, uint8_t area_grad=0, int16_t area_st_x=-32768, int16_t area_st_y=-32768){
      

      uint8_t width=0;
      uint8_t height=0;

      if(area_st_x==-32768){
        area_st_x=area_x;
      }
      if(area_st_y==-32768){
        area_st_y=area_y;
      }
      if(area_grad==GRAD_0 || area_grad==GRAD_180){
        width=area_width;
        height=area_height;
      }else{
        width=area_height;
        height=area_width;
      }
      
      for (uint8_t ObjS=0; ObjS<_COUNT_OBJ; ObjS++) {
        
        if(objects[ObjS].type>0){              

          uint8_t objS_width=0;
          uint8_t objS_height=0;
          if(objects[ObjS].grad==GRAD_0 || objects[ObjS].grad==GRAD_180){
            objS_width=pgm_read_byte(&spriteData[objects[ObjS].sprite].width);
            objS_height=pgm_read_byte(&spriteData[objects[ObjS].sprite].height);
          }else{
            objS_width=pgm_read_byte(&spriteData[objects[ObjS].sprite].height);
            objS_height=pgm_read_byte(&spriteData[objects[ObjS].sprite].width);
          }

          CollisionResult dataCollMS = Collision_rs(
                            area_x, area_y, area_st_x, area_st_y, width, height,
                            objects[ObjS].x, objects[ObjS].y, objects[ObjS].st_x, objects[ObjS].st_y, objS_width, objS_height
                        );
          

          if(dataCollMS.side != COLLISION_NONE){
            Collision_area_obj(area_type, area_data, &objects[ObjS],  dataCollMS.side, dataCollMS.depth, area_x, area_y, width, height);
          }
        }
      }
      for (uint8_t ObjST=0; ObjST<_COUNT_OBJ_STAT; ObjST++) {
        
        if(objects_stat[ObjST].type>0){

          uint8_t objST_width=0;
          uint8_t objST_height=0;
          if(objects_stat[ObjST].grad==GRAD_0 || objects_stat[ObjST].grad==GRAD_180){
            objST_width=pgm_read_byte(&spriteData[objects_stat[ObjST].sprite].width);
            objST_height=pgm_read_byte(&spriteData[objects_stat[ObjST].sprite].height);
          }else{
            objST_width=pgm_read_byte(&spriteData[objects_stat[ObjST].sprite].height);
            objST_height=pgm_read_byte(&spriteData[objects_stat[ObjST].sprite].width);
          }

          CollisionResult dataCollMS = Collision_rs(
                            area_x, area_y, area_st_x, area_st_y, width, height,
                            objects_stat[ObjST].x, objects_stat[ObjST].y, objects_stat[ObjST].x, objects_stat[ObjST].y, objST_width, objST_height
                        );
          

          if(dataCollMS.side != COLLISION_NONE){
            

            Collision_area_stat(area_type, area_data, &objects_stat[ObjST], dataCollMS.side, dataCollMS.depth, area_x, area_y, width, height);
            
          }
        }
      }
    };

    // Алгоритм:
    //  1. Вычисляются пересечения по осям (XS, YS). Если оба > 0 — есть столкновение.
    //  2. Вычисляется относительный вектор движения (Z_VX1, Z_VY1) — разность скоростей.
    //  3. Если вектор нулевой — объекты не двигаются друг относительно друга;
    //     вызывается detectCollisionSimple() (по минимальной глубине).
    //  4. Если движение только по одной оси — сторона определяется сразу.
    //  5. Если движение по обеим осям — вычисляется предыдущее положение первого
    //     объекта в системе координат второго (Z_PX1, Z_PY1) и проверяется, было ли
    //     столкновение по осям ДО текущего кадра. Если да — рекурсивно вызывается
    //     Collision_rs() с «шагом назад» (предыдущие позиции сдвигаются на вектор
    //     скорости). Это позволяет «отмотать» время и найти момент первого касания.
    //  6. Если столкновения до кадра не было — определяется, по какой оси произошло
    //     первое касание, с помощью линейной интерполяции (RS_Y = Z_VY1*Z_RX/Z_VX1).
    //
    //  X1, Y1   — текущие координаты первого объекта;
    //  PX1, PY1 — предыдущие координаты первого объекта;
    //  W1, H1   — размеры первого объекта;
    //  X2, Y2   — координаты второго объекта;
    //  PX2, PY2 — предыдущие координаты второго объекта;
    //  W2, H2   — размеры второго объекта.
    //
    //       Если объекты не двигаются (Z_VX1==0 && Z_VY1==0), сторона определяется
    //       по минимальной глубине проникновения (detectCollisionSimple()). Это не
    //       всегда физически корректно, но работает для статичных объектов.
    CollisionResult Collision_rs(
          int16_t X1, int16_t Y1, int16_t PX1, int16_t PY1, uint8_t W1, uint8_t H1,
          int16_t X2, int16_t Y2, int16_t PX2, int16_t PY2, uint8_t W2, uint8_t H2
      ){
      CollisionResult result_coll = {COLLISION_NONE, 0, 0};
      
      int16_t XS=max(0, min(X1 + W1, X2 + W2) - max(X1, X2));
      int16_t YS=max(0, min(Y1 + H1, Y2 + H2) - max(Y1, Y2));
      
      if(XS>0 && YS>0){
        
        //Расчет относительного вектора движения объектов
        int16_t Z_VX1=(X1-PX1)-(X2-PX2);
        int16_t Z_VY1=(Y1-PY1)-(Y2-PY2);
        if(Z_VX1==0 && Z_VY1==0 ){
          //result_coll = detectCollisionSimple(X1, Y1, W1, H1, X2, Y2, W2, H2);
          result_coll = detectCollisionSimple(
            X1, Y1, W1, H1,
            X2, Y2, W2, H2
          ) ;
        }else if(Z_VX1==0){
          if(Z_VY1>0){
            result_coll.side=COLLISION_BOTTOM;
            result_coll.depth=Y1 + H1 - Y2;
          }else{
            result_coll.side=COLLISION_TOP;
            result_coll.depth=Y2 + H2 - Y1;
          }
        }else if(Z_VY1==0){
          if(Z_VX1>0){
            result_coll.side=COLLISION_RIGHT;
            result_coll.depth=X1 + W1 - X2;
          }else{
            result_coll.side=COLLISION_LEFT;
            result_coll.depth=X2 + W2 - X1;
          }
        }else{
          // Расчет координат первого объекта по отношению к второму.
          int16_t Z_X1=X1-X2;
          int16_t Z_Y1=Y1-Y2;
          
          // Расчет предыдущего положения первого объекта в новой системе координат.
          int16_t Z_PX1=Z_X1-Z_VX1;
          int16_t Z_PY1=Z_Y1-Z_VY1;
          
          //Расчет колизии по осям до столкновения
          int16_t Z_PXS=max(0, min(Z_PX1 + W1, W2) - max(Z_PX1, 0));
          int16_t Z_PYS=max(0, min(Z_PY1 + H1, H2) - max(Z_PY1, 0));
          if(Z_PXS>0 && Z_PYS>0){
            result_coll = Collision_rs(
                  X1, Y1, PX1-(X1-PX1), PY1-(Y1-PY1), W1, H1,
                  X2, Y2, PX2-(X2-PX2), PY2-(Y2-PY2), W2, H2
                  );
          }else if(Z_PXS>0){
            if(Z_VY1>0){
              result_coll.side=COLLISION_BOTTOM;
              result_coll.depth=Y1 + H1 - Y2;
            }else{
              result_coll.side=COLLISION_TOP;
              result_coll.depth=Y2 + H2 - Y1;
            }
          }else if(Z_PYS>0){
            if(Z_VX1>0){
              result_coll.side=COLLISION_RIGHT;
              result_coll.depth=X1 + W1 - X2;
            }else{
              result_coll.side=COLLISION_LEFT;
              result_coll.depth=X2 + W2 - X1;
            }
          }else{
            int16_t Z_RX=(Z_VX1>0 ? -(Z_PX1+W1): Z_PX1-W2);
            int16_t Z_RY=(Z_VY1>0 ? -(Z_PY1+H1): Z_PY1-H2);
            
            float RS_Y=(Z_VY1*Z_RX)/Z_VX1;
            
            if(RS_Y<Z_RY){
              if(Z_VX1>0){
                result_coll.side=COLLISION_RIGHT;
                result_coll.depth=X1 + W1 - X2;
              }else{
                result_coll.side=COLLISION_LEFT;
                result_coll.depth=X2 + W2 - X1;
              }
            }else{
              if(Z_VY1>0){
                result_coll.side=COLLISION_BOTTOM;
                result_coll.depth=Y1 + H1 - Y2;
              }else{
                result_coll.side=COLLISION_TOP;
                result_coll.depth=Y2 + H2 - Y1;
              }
            }
          }
        }
      }
      if(result_coll.side==COLLISION_LEFT || result_coll.side==COLLISION_RIGHT){
        result_coll.overlap=verticalOverlap(Y1, H1, Y2, H2);
      }else if(result_coll.side==COLLISION_TOP || result_coll.side==COLLISION_BOTTOM){
        result_coll.overlap=horizontalOverlap(X1, W1, X2, W2);
      }
      return result_coll;
    };
    
    // Упрощённая проверка столкновения (без учёта движения).
    // Используется, когда объекты не двигаются друг относительно друга.
    // Сторона определяется по минимальной глубине проникновения:
    // перебираются 4 варианта (BOTTOM, TOP, LEFT, RIGHT) и выбирается тот,
    // у которого глубина минимальна. depth ограничивается 255.
    CollisionResult detectCollisionSimple(
        int16_t X1, int16_t Y1, uint8_t W1, uint8_t H1,
        int16_t X2, int16_t Y2, uint8_t W2, uint8_t H2
      ) {
      CollisionResult result_coll = {COLLISION_NONE, 0, 0};
      
      if (X1 + W1 > X2 && X1 < X2 + W2 && Y1 + H1 > Y2 && Y1 < Y2 + H2) {
        int16_t minDepth = (Y1 + H1) - Y2;
        result_coll.side = COLLISION_BOTTOM;

        if (((Y2 + H2) - Y1) < minDepth) {
          minDepth = (Y2 + H2) - Y1;
          result_coll.side = COLLISION_TOP;
        }
        if (((X2 + W2) - X1) < minDepth) {
          minDepth = (X2 + W2) - X1;
          result_coll.side = COLLISION_LEFT;
        }
        if (((X1 + W1) - X2) < minDepth) {
          minDepth = (X1 + W1) - X2;
          result_coll.side = COLLISION_RIGHT;
        }
        
        result_coll.depth = minDepth > 255 ? 255 : minDepth;
      };
      
      return result_coll;
    };

    // Длина горизонтального перекрытия двух прямоугольников (в пикселях).
    // Возвращает 0, если перекрытия нет.
    uint8_t horizontalOverlap(int16_t x1, uint8_t w1, int16_t x2, uint8_t w2) {
        int16_t overlapX = max(0, 
                                min(x1 + w1, x2 + w2) - max(x1, x2));
        

        return overlapX > 0 ? overlapX : 0;
    };

    // Длина вертикального перекрытия двух прямоугольников (в пикселях).
    // Возвращает 0, если перекрытия нет.
    uint8_t verticalOverlap(int16_t y1, uint8_t h1, int16_t y2, uint8_t h2) {
        
        int16_t overlapY = max(0, 
                                min(y1 + h1, y2 + h2) - max(y1, y2));
        

        return overlapY > 0 ? overlapY : 0;
    };

    // Возвращает габариты спрайта (ширина и высота) без загрузки остальных полей
    // SpriteData. Используется, когда нужно только узнать размер.
    SpriteGabarit getGabarit(uint8_t sprite){
      SpriteGabarit gabarit;
      gabarit.width=pgm_read_byte(&spriteData[sprite].width);
      gabarit.height=pgm_read_byte(&spriteData[sprite].height);
      return gabarit;
    }


    // Возвращает индекс динамического объекта в массиве objects[].
    // Если указатель не принадлежит массиву — возвращает 255.
    uint8_t getIndexObject(_TYPE_OBJECT_G* Object){
      if(Object >= objects && Object < objects + _COUNT_OBJ) return Object - objects;
      return 255;
    }

    // То же для статичных объектов (objects_stat[]).
    uint8_t getIndexObject(_TYPE_OBJECT_S* Object){
      if(Object >= objects_stat && Object < objects_stat + _COUNT_OBJ_STAT) return Object - objects_stat;
      return 255;
    }
};


//void rsch(uint8_t r){
//  long int tn=millis();
//  data[r]=tn-tt;
//  tt=tn;
//}

