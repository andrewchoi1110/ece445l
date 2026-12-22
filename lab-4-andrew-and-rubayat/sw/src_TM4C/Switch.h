// Header File for Swith 
// Rubayat Areen, Andrew Choi

#ifndef SWITCH_H
#define SWITCH_H

#include <stdint.h>

void Switch_Init(void);

// Read the inputs from PE0 to PE4
uint32_t Switch_In(void);

// Call every 10m from ISR 
void Switch_10ms_Handler(void);

// Returns bitmask of events since last call
uint32_t Switch_GetPressedEvents(void);

#endif
