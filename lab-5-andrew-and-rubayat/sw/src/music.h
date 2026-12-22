// File **********music.h***********
// Lab 5
// Programs to play pre-programmed music and respond to switch
// inputs.
// EE445L Spring 2025


//-------------- Music_Init ----------------
// activate SysTick, Timer0 and Timer1 periodic interrupts,
// and DAC
// Inputs: none
// Outputs: none
// called once

#include <stdint.h>
void Music_Init(void);

void Music_ISR(void);

void Music_ChooseSong(uint32_t song);

