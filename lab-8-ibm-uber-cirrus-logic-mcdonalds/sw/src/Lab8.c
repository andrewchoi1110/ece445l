// Lab8.c
// Runs on RSLK2 with TM4C123 (not LM4F120)
//
// Jan 12, 2025
// Bump switches
//   TM4C MSPM0
//   PA5  PA27    Left, Bump 0,
//   PF0  PB15    Center Left, Bump 1,
//   PB3  PA28    Center Right, Bump 2
//   PC4  PA31    Right, Bump 3

// Motor
//   TM4C MSPM0
//   PF2  PB4  Motor_PWML, ML+, IN3, PWM M1PWM6
//   PF3  PB1  Motor_PWMR, MR+, IN1, PWM M1PWM7
//   PA3  PB0  Motor_DIR_L,ML-, IN4, GPIO 0 means forward, 1 means backward
//   PA2  PB16 Motor_DIR_R,MR-, IN2, GPIO 0 means forward, 1 means backward

// tachometer
//   TM4C MSPM0
//   PB7  PB8  ELA  T0CCP1
//   PB2  PB12 ERA  T3CCP0

// SSD1306 I2C OLED
//   TM4C MSPM0
//   PA6  PB2  SCL I2C clock
//   PA7  PB3  SDA I2C data

// IR analog distance sensors
//   TM4C MSPM0
//   PE4  PA26 Right  Ain9
//   PE5  PB24 Center Ain8
//   PE1  PA24 Left   Ain2

// LaunchPad pins
//   PF1 red LED
//   PF2 blue LED  (shared with Motor_PWML – LED disabled when motors run)
//   PF3 green LED (shared with Motor_PWMR – LED disabled when motors run)
//   PF4 S2 negative logic switch
//   PF0 S1 negative logic switch

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "../inc/tm4c123gh6pm.h"
#include "../inc/LaunchPad.h"
#include "../inc/PLL.h"
#include "../inc/CortexM.h"
#include "../inc/Motor.h"
#include "../inc/MotorControl.h"
#include "../inc/Tachometer.h"
#include "CLI.h"

// -----------------------------------------------------------------------
// main
// -----------------------------------------------------------------------
int main(void)
{
    DisableInterrupts();

    /* 1. Set bus clock to 80 MHz via PLL */
    PLL_Init(Bus80MHz);

    /* 2. Initialise the motor controller:
     *    MC_init() internally calls Motor_Init(), Tachometer_Init(),
     *    and starts the 100 Hz Timer2A periodic ISR.
     *    Motors are stopped (MC_MODE_STOP) until the CLI commands otherwise. */
    MC_init();

    /* 3. Initialise the CLI (configures UART0 at 115 200 baud).
     *    Prints welcome banner and first prompt. */
    CLI_Init();

    /* 4. Enable all configured interrupts:
     *    – Timer0B  (left tachometer input capture,  IRQ 20)
     *    – Timer3A  (right tachometer input capture, IRQ 35)
     *    – Timer2A  (motor controller 100 Hz ISR,    IRQ 23)
     *    – UART0    (interrupt-driven Rx, optional)          */
    EnableInterrupts();

    /* 5. Foreground loop: process CLI characters and periodically
     *    print a status heartbeat (every ~1 second). */
    uint32_t heartbeat = 0;

    while(1){
        /* Non-blocking CLI character processing.
         * This drives the command parser one byte at a time. */
        CLI_Process();

        /* Optional heartbeat: print status every ~65535 loop iterations
         * (rough, since loop time varies).  Remove if terminal output is
         * too noisy during PI tuning. */
        heartbeat++;
        if(heartbeat >= 100000UL){
            heartbeat = 0;
            /* Uncomment the line below to enable automatic status output: */
            /* CLI_SystemStatus(); */
        }
    }
}
