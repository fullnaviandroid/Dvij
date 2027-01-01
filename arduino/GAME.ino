

//#include "base.h"
#include "mario.h"
//#include "sneik.h"
GameClass Game;
//SnakeGame Game;
bool prg=true;
MiniSSD1306 display;

void setup() {
  #if defined(ARDUINO_BLUEPILL_F103C8)
    SystemClock_Config_m();
    //MX_ADC1_Init();
    //HAL_ADCEx_Calibration_Start(&hadc1);
    //HAL_ADC_Start_DMA(&hadc1, (uint32_t*)&adcData, 1);
  #endif
  //Serial.begin(9600);
  delay(500);
  Game.init(&display);
  //randomSeed(analogRead(PA4));  // Для случайных чисел
  delay(500);
  
  //Game.Start();
  
}

void loop() {
  
  //if(Game.objects[0].x>200){Game.objects[0].nap_x=true;Game.objects[0].usk_x=-2;prg=true;}
  //if(Game.objects[0].x<50){Game.objects[0].nap_x=false;Game.objects[0].usk_x=2;}

  Game.tick();

  //Game.rs_numbers(Game.objects[0].x, 5, 5);
  //Game.rs_numbers(Game.objects[0].y, 5, 12, true);

  
  //Serial.println(1000/(tn-tt));
}
