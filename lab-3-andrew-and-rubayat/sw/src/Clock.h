#ifndef CLOCK_H
#define CLOCK_H

#include <stdint.h>

typedef struct{
  uint8_t hour;   // 0-11
  uint8_t minute; // 0-59
  uint8_t second; // 0-59
} ClockTime;

void Clock_Init(void);

// Call every 1 second
void Clock_1s_Tick(void);

// Call from main loop
void Clock_ProcessButtons(uint32_t pressedMask);

ClockTime Clock_Now(void);

ClockTime Clock_Alarm(void);

uint8_t Clock_AlarmArmed(void);

uint8_t Clock_SetMode(void);

uint8_t Clock_AlarmRinging(void);

void Clock_StopAlarm(void);

#endif



