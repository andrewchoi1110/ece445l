// ----------------------------------------------------------------------------
// Lab1.c
// Jonathan Valvano
// Andrew Choi
// Jan 21, 2026
// Possible main program to test the lab
// Feel free to edit this to match your specifications



// switch PE2
// LED PC6
#include <stdint.h>
#include "PLL.h"
#include "../inc/tm4c123gh6pm.h"


// port c
#define GPIO_PORTC_DATA_R (*((volatile uint32_t *)0x400063FC))
#define GPIO_PORTC_DIR_R (*((volatile uint32_t *)0x40006400))
#define GPIO_PORTC_AFSEL_R (*((volatile uint32_t *)0x40006420))
#define GPIO_PORTC_PUR_R (*((volatile uint32_t *)0x40006510))
#define GPIO_PORTC_DEN_R (*((volatile uint32_t *)0x4000651C))
#define GPIO_PORTC_CR_R (*((volatile uint32_t *)0x40006524))
#define GPIO_PORTC_AMSEL_R (*((volatile uint32_t *)0x40006528))

// port e
#define GPIO_PORTE_DATA_R (*((volatile uint32_t *)0x400243FC))
#define GPIO_PORTE_DIR_R (*((volatile uint32_t *)0x40024400))
#define GPIO_PORTE_AFSEL_R (*((volatile uint32_t *)0x40024420))
#define GPIO_PORTE_PUR_R (*((volatile uint32_t *)0x40024510))
#define GPIO_PORTE_DEN_R (*((volatile uint32_t *)0x4002451C))
#define GPIO_PORTE_CR_R (*((volatile uint32_t *)0x40024524))
#define GPIO_PORTE_AMSEL_R (*((volatile uint32_t *)0x40024528))




void Clock_Delay1ms(uint32_t n);
void LED_Init(void);
void LED_Out(uint32_t data);
void Switch_Init(void);
uint32_t Switch_In(void);

struct State {
  uint32_t out;
  uint32_t time;
  uint32_t next[2];
};
typedef const struct State State_t;

#define R0 0
#define T1 1
#define R1 2
#define T2 3
#define R2 4
#define T3 5
#define R3 6
#define T0 7

State_t FSM[8] = {
  {0, 10, {R0, T1}},
  {0, 10, {R1, T1}},
  {0, 10, {R1, T2}},
  {0, 10, {R2, T2}},
  {1, 10, {R2, T3}},
  {1, 10, {R3, T3}},
  {1, 10, {R3, T0}},
  {1, 10, {R0, T0}}
};

int main(void){
  PLL_Init(Bus80MHz); 
  LED_Init();
  Switch_Init();
  // Write something to declare required variables
  // Write something to initalize the state of the FSM, LEDs, and variables as needed

  uint32_t currstate = 0;
  uint32_t currswitch = 0;
  while(1){
    // read output
    LED_Out(FSM[currstate].out);
     // delay
     Clock_Delay1ms(FSM[currstate].time);
     // read switch
     currswitch = Switch_In();
     // transition to next state
     currstate = FSM[currstate].next[currswitch];

  } 
} 

void LED_Init(void){
    // Write something to initalize the GPIOs that drive the LEDs based on your EID as defined in the lab doc.

    // allow clock to activate for port C
    SYSCTL_RCGCGPIO_R |= 0x00000004;
    // allow clock to be fully ready
    while ((SYSCTL_PRGPIO_R & 0x04) == 0x00) {};
    // PC6 out
    GPIO_PORTC_DIR_R |= 0x40;
    // disable alt function on PC6
    GPIO_PORTC_AFSEL_R &= ~0x40;
    // enable digital I/O function on PC6
    GPIO_PORTC_DEN_R |= 0x40; 


    
    

    

}
void LED_Out(uint32_t data){
    // write something that sets the state of the GPIO pin as required

// make PC6 high
if (data == 1)
{
  GPIO_PORTC_DATA_R |= 0x40;
}
// make PC6 low
else 
{
  GPIO_PORTC_DATA_R &= ~0x40;
}


}
void Switch_Init(void){
    // write something to initalize the GPIO that take input from the switches based on your EID as defined in the lab doc

    // allow clock to activate for port E
    SYSCTL_RCGCGPIO_R |= 0x00000010;
    // allow clock to be fully ready
    while ((SYSCTL_PRGPIO_R & 0x00000010) == 0x00) {};
    // PE2 in
    GPIO_PORTE_DIR_R &= ~0x04;
    // disable alt function on PE2
    GPIO_PORTE_AFSEL_R &= ~0x04;
    // enable digital I/O function on PE2
    GPIO_PORTE_DEN_R |= 0x04; 
}
uint32_t Switch_In(void){
  // write something that reads the state of the GPIO pin as required

// check to see if PE2 is pressed or not
return ((GPIO_PORTE_DATA_R & 0x04) >> 2);
 
}

void Clock_Delay(uint32_t ulCount){
  while(ulCount){
    ulCount--;
  }
}

// ------------Clock_Delay1ms------------
// Simple delay function which delays about n milliseconds.
// Inputs: n, number of msec to wait
// Outputs: none
void Clock_Delay1ms(uint32_t n){
  while(n){
    Clock_Delay(23746);  // 1 msec, tuned at 80 MHz, originally part of LCD module
    n--;
  }
}


