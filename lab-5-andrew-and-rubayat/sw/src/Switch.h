// File **********Switch.h***********
// Lab 5
// Programs to interface with Switch buttons   
// Spring 2025

// 2-bit input, positive logic switches, positive logic software

    // write this
    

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

