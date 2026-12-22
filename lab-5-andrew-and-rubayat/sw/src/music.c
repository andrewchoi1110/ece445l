// File **********music.c***********
// Spring 2025

#include <stdint.h>
#include "TLV5616.h"
#include "music.h"
#include "mailbox.h"
#include "Timer2A.h"  
#include "../inc/tm4c123gh6pm.h"


// 32-sample waveforms
const uint16_t Flute[32] = {
 1007,1252,1374,1548,1698,1797,1825,1797,
 1675,1562,1383,1219,1092,1007, 913, 890,
  833, 847, 810, 777, 744, 674, 598, 551,
  509, 476, 495, 533, 589, 659, 758, 876
};

const uint16_t Trumpet[32] = {
 1007,1086,1156,1194,1067, 789, 303,  99,
  789,1510,1476,1173,1067,1037,1084,1062,
 1011,1015,1045,1062,1011,1011,1058,1113,
 1084,1075,1079,1105,1088,1049,1015,1045
};

const uint16_t increaseNote[32] = {

};

static volatile uint32_t Index = 0;
static volatile uint32_t Song  = 0; // 0=Flute, 1=Trumpet

void Music_Init(void){
  Index = 0;
  Song  = 0;
  Timer2A_Init(Music_ISR, 4000, 1); // 20kHz sample rate at 80MHz

SYSCTL_RCGCGPIO_R |= 0x20;       // Port F clock
while((SYSCTL_PRGPIO_R & 0x10) == 0){};  // wait
GPIO_PORTF_DIR_R |= 0x04;        // PF2 output
GPIO_PORTF_AFSEL_R &= ~0x04;    // 3) regular GPIO
GPIO_PORTF_DEN_R |= 0x04;        // PF2 digital enable
GPIO_PORTF_AMSEL_R &= ~0x04;    // 5) disable analog
GPIO_PORTF_PCTL_R  &= ~0x00FFFFFF;
}

void Music_ISR(void){
  // apply song change if new mailbox message exists
  GPIO_PORTF_DATA_R |= 0x04;
  uint32_t msg;
  if(Mailbox_Recv(&msg)){
    Song = (msg != 0);
    Index = 0;
  }

  uint16_t sample = (Song==0) ? Flute[Index] : Trumpet[Index];
  DAC_Out(sample);
  Index = (Index + 1) & 31;
  GPIO_PORTF_DATA_R &= ~0x04;
}

void Music_ChooseSong(uint32_t song){
  Song = (song != 0);
  Index = 0;
}

