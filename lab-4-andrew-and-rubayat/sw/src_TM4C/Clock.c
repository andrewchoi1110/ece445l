// Rubayat Areen, Andrew Choi
// Simple Digital Clock + Alarm Logic

#include <stdint.h>
#include "Clock.h"
extern void DisableInterrupts(void);
extern void EnableInterrupts(void);

static ClockTime CurrentTime;
static ClockTime AlarmTime;
static volatile uint8_t AlarmLatched = 0;

static uint8_t AlarmArmed;
static uint8_t SetMode;
static uint8_t AlarmRinging;

// Initialize clock
void Clock_Init(void){

  // Start at 00:00:00
  CurrentTime.hour = 0;
  CurrentTime.minute = 0;
  CurrentTime.second = 0;

  // Default alarm at 6:00 AM
  AlarmTime.hour = 6;
  AlarmTime.minute = 0;
  AlarmTime.second = 0;

  AlarmArmed = 0;
  SetMode = 0;
  AlarmRinging = 0;
}


// Called every second
void Clock_1s_Tick(void){
  // increment time (your existing code)
  CurrentTime.second++;
  if(CurrentTime.second >= 60){
    CurrentTime.second = 0;
    CurrentTime.minute++;
    if(CurrentTime.minute >= 60){
      CurrentTime.minute = 0;
      CurrentTime.hour = (CurrentTime.hour + 1) % 24;
    }
  }

  // If we've moved OFF the alarm minute, allow alarm to trigger again next time
  if(!(CurrentTime.hour == AlarmTime.hour && CurrentTime.minute == AlarmTime.minute)){
    AlarmLatched = 0;
  }

  // Trigger alarm once per matching minute
  if(AlarmArmed && !AlarmLatched &&
     CurrentTime.hour == AlarmTime.hour &&
     CurrentTime.minute == AlarmTime.minute){
    AlarmRinging = 1;
    AlarmLatched = 1;   // prevents retriggering during the same minute
  }
}


// Handle button presses
/*
    Button Map:
    SW0, + Hour
    SW1, + Minute
    SW2, Arm / Disarm Alarm
    SW3, Toggle Set Mode
    SW4, Stop Alarm
*/
extern void DisableInterrupts(void);
extern void EnableInterrupts(void);

void Clock_ProcessButtons(uint32_t pressed){
  DisableInterrupts(); 

  // SW3: toggle set mode
  if(pressed & (1U<<3)) {
    SetMode ^= 1;
  }

  // SW2: arm/disarm
  if(pressed & (1U<<2)){
    AlarmArmed ^= 1;
    if(!AlarmArmed){
      AlarmRinging = 0;
      AlarmLatched = 0;
    }
  }

  // SW4: stop alarm
  if(pressed & (1U<<4)) AlarmRinging = 0;

  ClockTime *T = SetMode ? &AlarmTime : &CurrentTime;

  if(pressed & (1U<<0))
    T->hour = (T->hour + 1) % 24;

  if(pressed & (1U<<1)){
    if(++T->minute >= 60){
      T->minute = 0;
      T->hour = (T->hour + 1) % 24;
    }
  }

  if(!SetMode && (pressed & 0x03))
    CurrentTime.second = 0;

  EnableInterrupts();   
}


// Getters
extern void DisableInterrupts(void);
extern void EnableInterrupts(void);

ClockTime Clock_Now(void){
  ClockTime t;
  DisableInterrupts();
  t = CurrentTime;
  EnableInterrupts();
  return t;
}

ClockTime Clock_Alarm(void){
  ClockTime a;
  DisableInterrupts();
  a = AlarmTime;
  EnableInterrupts();
  return a;
}

uint8_t Clock_AlarmArmed(void){
  uint8_t v;
  DisableInterrupts(); v = AlarmArmed; EnableInterrupts();
  return v;
}
uint8_t Clock_AlarmRinging(void){
  uint8_t v;
  DisableInterrupts(); v = AlarmRinging; EnableInterrupts();
  return v;
}

uint8_t Clock_GetMode(void){
  uint8_t v;
  DisableInterrupts(); v = SetMode; EnableInterrupts();
  return v;
}

void Clock_StopAlarm(void){
  DisableInterrupts();
  AlarmRinging = 0;
  EnableInterrupts();
}

