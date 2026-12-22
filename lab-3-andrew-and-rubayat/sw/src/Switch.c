// Switch Driver
// Rubayat Areen, Andrew Choi

#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"

#define DEBOUNCE_TIME 10

// Debounce counters 
static uint8_t debounceCount[6];
// Debounced switch values 
static uint32_t debouncedState;
// Previous debounced state 
static uint32_t prevState;
// Press flag if the switch is pressed
static volatile uint32_t pressFlag;

void Switch_Init(void){
  SYSCTL_RCGCGPIO_R |= 0x10;      // 1) activate clock for Port E
  while((SYSCTL_PRGPIO_R & 0x10) == 0){};  // wait
  GPIO_PORTE_DIR_R   &= ~0x3F;    // 2) PE4-0 input
  GPIO_PORTE_AFSEL_R &= ~0x3F;    // 3) regular GPIO
  GPIO_PORTE_DEN_R   |=  0x3F;    // 4) enable digital
  GPIO_PORTE_AMSEL_R &= ~0x3F;    // 5) disable analog
  GPIO_PORTE_PCTL_R  &= ~0x00FFFFFF;

  for(int i = 0; i < 6; i++){
    debounceCount[i] = 0;
  }
  debouncedState = 0;
  prevState = 0;
  pressFlag = 0;
}

uint32_t Switch_In(void){
  // returns bits 0..4 = 1 if pressed
  return (GPIO_PORTE_DATA_R) & 0x3F;
}

// Hander for the swith called every 10ms
void Switch_10ms_Handler(void){
  // Read raw inputs
  uint32_t raw = Switch_In();
  for(int i = 0; i < 6; i++){
    // Current raw bit
    uint32_t currBit = (raw >> i) & 1U;
    // Current debounced bit
    uint32_t stableBit = (debouncedState >> i) & 1U;
    // If input changed start debounce
    if(currBit != stableBit){
      // Count how long it stays different
      if(debounceCount[i] < 5){
        debounceCount[i]++;
      }
      // If stable for ~50ms, accept new value
      if(debounceCount[i] >= 5){
        if(currBit){
          debouncedState |= (1U << i);
        }
        else{
          debouncedState &= ~(1U << i);
        }
        debounceCount[i] = 0;
      }
    }
    else{
      // No change, then reset counter
      debounceCount[i] = 0;
    }
  }
  // Detect rising edges from 0 to 1
  uint32_t rising = debouncedState & ~prevState;
  // Save press events
  pressFlag |= rising;
  // Update previous state
  prevState = debouncedState;
}

// Get press events and clear them
uint32_t Switch_GetPressedEvents(void){
  uint32_t result = pressFlag;
  pressFlag = 0;
  return result;
}

