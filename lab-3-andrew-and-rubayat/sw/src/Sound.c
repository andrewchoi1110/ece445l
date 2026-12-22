// Sound Driver
// Rubayat Areen, Andrew Choi

#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"

void Sound_Init(uint32_t period){
  SYSCTL_RCGCGPIO_R |= 0x08;
  (void)SYSCTL_RCGCGPIO_R;

  GPIO_PORTD_DIR_R |= 0x01; // Make PD0 a output
  GPIO_PORTD_DEN_R |= 0x01;
  GPIO_PORTD_AFSEL_R &= ~0x01;
  GPIO_PORTD_AMSEL_R &= ~0x01;
  GPIO_PORTD_PCTL_R &= ~0x0000000F;

  GPIO_PORTD_DATA_R &= ~0x01;

  NVIC_ST_CTRL_R = 0;                 // disable SysTick
  NVIC_ST_RELOAD_R = period - 1;      // reload
  NVIC_ST_CURRENT_R = 0;              // clear
  NVIC_SYS_PRI3_R = (NVIC_SYS_PRI3_R & 0x00FFFFFF) | 0x20000000; // priority 1
  NVIC_ST_CTRL_R = 0x0007;            // enable, core clk, interrupts
}

void Sound_Off(void){
  // ensure Port D clock is on and PD0 is a valid GPIO output
  SYSCTL_RCGCGPIO_R |= 0x08;
  (void)SYSCTL_RCGCGPIO_R;

  GPIO_PORTD_DIR_R |= 0x01;
  GPIO_PORTD_DEN_R |= 0x01;
  GPIO_PORTD_AFSEL_R &= ~0x01;
  GPIO_PORTD_AMSEL_R &= ~0x01;
  GPIO_PORTD_PCTL_R &= ~0x0000000F;

  NVIC_ST_CTRL_R = 0;          // stop SysTick
  GPIO_PORTD_DATA_R &= ~0x01;  // PD0 low
}

void SysTick_Handler(void){
  GPIO_PORTD_DATA_R ^= 0x01;   // toggle PD0
}
