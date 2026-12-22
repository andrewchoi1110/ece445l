// LCD.h
// Andrew Choi, Rubayat Areen

#ifndef LCD_H
#define LCD_H

#include <stdint.h>
#include "Clock.h"   // for ClockTime type

void LCD_SetTheme(uint8_t white);

// Initialize LCD and draw static labels
void LCD_Init(void);

// Draw current time (HH:MM:SS)
void Graphics_DrawTime(ClockTime t);

// Draw alarm time + armed status
void Graphics_DrawAlarm(ClockTime a, uint8_t armed);

// Draw a status message on screen
void Graphics_DrawStatus(const char *msg);

void Analog_Init(void);
void Analog_Draw(ClockTime t);

#endif // LCD_H
