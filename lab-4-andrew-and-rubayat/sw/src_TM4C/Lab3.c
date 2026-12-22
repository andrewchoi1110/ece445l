// Lab3.c
// Authors: Rubayat Areen, Andrew Choi

#include <stdint.h>
#include "../inc/ST7735.h"
#include "../inc/Timer0A.h"

#include "Clock.h"
#include "Switch.h"
#include "Sound.h"
#include "LCD.h"
#include "Lab3.h"

// CortexM.s / CortexM.c (Valvano support)
void DisableInterrupts(void);
void EnableInterrupts(void);



#define TIMER0A_1MS_PERIOD   80000   // 80MHz / 1000 = 80,000

static volatile uint32_t counter = 0;
static volatile uint8_t  redraw = 0;   // set once per second by ISR
static uint32_t SoundPeriod = 40000; // default = 1kHz at 80MHz
static uint8_t BgWhite = 0;

static void CycleTone(void){
  // 1kHz -> 500Hz -> 2kHz -> back to 1kHz
  if(SoundPeriod == 40000)      SoundPeriod = 80000;  // 500 Hz
  else if(SoundPeriod == 80000) SoundPeriod = 20000;  // 2 kHz
  else                          SoundPeriod = 40000;  // 1 kHz
}

void Lab3_ForceRedraw(void){
  redraw = 1;
}

static void Lab3_1msTask(void){
  counter++;

  // debounce every 10ms
  // if((counter % 10) == 0){
  //   Switch_10ms_Handler();
  // }

  // advance clock once per second
  if((counter % 1000) == 0){
    Clock_1s_Tick();
    redraw = 1;
  }
}

void Lab3_Init(void){
  DisableInterrupts();

  Clock_Init();
  // Switch_Init();
  LCD_Init();

  // draw immediately at boot
  Graphics_DrawTime(Clock_Now());
  Graphics_DrawAlarm(Clock_Alarm(), Clock_AlarmArmed());
  Graphics_DrawStatus("       ");
  Analog_Init();
  Analog_Draw(Clock_Now());

  // start 1ms periodic timer interrupt
  Timer0A_Init(&Lab3_1msTask, TIMER0A_1MS_PERIOD, 2);

  Sound_Off();

  EnableInterrupts();
}

void Lab3_Loop(void){
  static uint8_t soundOn = 0;

  // redraw once per second (or after a button press)
  if(redraw){
    redraw = 0;

    ClockTime now  = Clock_Now();
    ClockTime alarm = Clock_Alarm();

    Graphics_DrawTime(now);
    Graphics_DrawAlarm(alarm, Clock_AlarmArmed());
    Analog_Draw(now);

    if(Clock_AlarmRinging()){
        Graphics_DrawStatus("WAKE UP!");

        // Top-right: show tone
        ST7735_SetCursor(14,0); 
        ST7735_OutString("     "); 
        ST7735_SetCursor(14,0);

        ST7735_OutUDec(80000000/(2*SoundPeriod));
        ST7735_OutString("Hz");

        } else {
        Graphics_DrawStatus("       ");

        ST7735_SetCursor(14,0);
        ST7735_OutString("     ");
        }
  }

  // buttons
  // uint32_t pressed = Switch_GetPressedEvents();

  // SW5: toggle background
    // if(pressed & (1U<<5)){
    //     BgWhite ^= 1;

    //     LCD_SetTheme(BgWhite);

    //     redraw = 1;
    //     return; // prevent other button actions
    // }

    // if(pressed){

    // if(Clock_AlarmRinging()){

    //     // SW1: cycle tone (do NOT also increment minute)
    //     if(pressed & (1U<<1)){
    //     CycleTone();

    //     // if sound is currently on, restart it with new period
    //     if(soundOn){
    //         Sound_Init(SoundPeriod);
    //     }

    //     redraw = 1;
    //     return; 
    //     }

    //     // SW4: stop alarm
    //     if(pressed & (1U<<4)){
    //     Clock_StopAlarm();
    //     redraw = 1;
    //     return; 
    //     }

    //     return;
    // }

    // Clock_ProcessButtons(pressed);
    // redraw = 1;
    // }

  // sound
  if(Clock_AlarmRinging()){
    if(!soundOn){
      Sound_Init(SoundPeriod);
      soundOn = 1;
    }
  } else {
    if(soundOn){
      Sound_Off();
      soundOn = 0;
    }
  }
}


