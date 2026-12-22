// -----------------------------------------------------------------------
// MotorControl.c
// Jonathan Valvano / Lab 8  –  Jan 12, 2025
//
// Periodic PI motor speed controller running at 100 Hz (10 ms period)
// via Timer2A interrupt.
//
// Modes (not in original header; CLI declares the prototypes locally):
//   MC_MODE_STOP (0)  – coast both motors, hold integrals at zero
//   MC_MODE_OPEN (1)  – open-loop: duty set externally via MC_SetDuty()
//   MC_MODE_INC  (2)  – incremental: duty ±1 per step from sign of error
//   MC_MODE_INT  (3)  – integral:    duty += Ki * error  (accumulate)
//   MC_MODE_PI   (4)  – proportional-integral
//
// Controller equation (INT / PI):
//   error      = desired – actual            [0.1 RPM units]
//   integral  += error                       [accumulates each step]
//   U_p        = Kp1 * error    / Kp2        [proportional term]
//   U_i        = Ki1 * integral / Ki2        [integral term]
//   duty_new   = U_p + U_i                   [clamped to MOTORMIN..MOTORMAX]
//
// Anti-windup: integral is clamped when duty would saturate.
//
// Dump buffer: filled with actual speeds immediately after every
// MC_SetDesiredSpeed() call; holds DUMPSIZE=200 samples (2 s at 100 Hz).
// -----------------------------------------------------------------------

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "../inc/tm4c123gh6pm.h"
#include "../inc/CortexM.h"
#include "../inc/Motor.h"
#include "../inc/Timer2A.h"
#include "../inc/MotorControl.h"
#include "../inc/Tachometer.h"
#include "../inc/UART0int.h"

// -----------------------------------------------------------------------
// Private state
// -----------------------------------------------------------------------

/* Controller mode (see MC_MODE_* constants in MotorControl.h addition) */
#define MC_MODE_STOP 0
#define MC_MODE_OPEN 1
#define MC_MODE_INC  2
#define MC_MODE_INT  3
#define MC_MODE_PI   4

static uint32_t Mode          = MC_MODE_STOP;

/* Desired speeds in 0.1 RPM */
static volatile uint32_t DesiredLeft  = 1000;   /* 100.0 RPM default */
static volatile uint32_t DesiredRight = 1000;

/* PID gains: Kp = Kp1/Kp2,  Ki = Ki1/Ki2
 * Default: Kp = 1/10 = 0.1,  Ki = 1/100 = 0.01  (conservative) */
static volatile int32_t Kp1 = 1,  Kp2 = 10;
static volatile int32_t Ki1 = 1,  Ki2 = 100;

/* Last computed errors and actuator outputs (in 0.1 RPM and duty counts) */
static volatile int32_t LeftE  = 0, RightE  = 0;
static volatile int32_t LeftU  = 0, RightU  = 0;

/* Running integrals (sum of errors) */
static volatile int32_t LeftIntegral  = 0;
static volatile int32_t RightIntegral = 0;

/* Current duty cycles (MOTORMIN..MOTORMAX) */
static volatile int32_t LeftDuty  = 0;
static volatile int32_t RightDuty = 0;

/* Time counter: incremented every ISR call (10 ms each).
 * Reset to 0 by MC_SetDesiredSpeed(). */
static volatile uint32_t Time = 0;

/* Dump buffers: DUMPSIZE entries of actual speed [0.1 RPM] */
static uint32_t DumpLeft [DUMPSIZE];
static uint32_t DumpRight[DUMPSIZE];
static volatile uint32_t DumpIndex = 0;   /* next write position */

// -----------------------------------------------------------------------
// Private helpers
// -----------------------------------------------------------------------

/* Clamp val to [lo, hi] */
static int32_t Clamp(int32_t val, int32_t lo, int32_t hi)
{
    if(val < lo) return lo;
    if(val > hi) return hi;
    return val;
}

// -----------------------------------------------------------------------
// Periodic controller ISR  (called by Timer2A every 10 ms)
// -----------------------------------------------------------------------
static void ControllerISR(void)
{
    /* --- 1. Update stopped-detection watchdog --- */
    Tachometer_CheckForStopped();

    /* --- 2. Read actual speeds --- */
    int32_t actualLeft  = Tachometer_GetLeftrpm();
    int32_t actualRight = Tachometer_GetRightrpm();

    /* --- 3. Log to dump buffer while space remains --- */
    if(DumpIndex < DUMPSIZE){
        DumpLeft [DumpIndex] = (uint32_t)actualLeft;
        DumpRight[DumpIndex] = (uint32_t)actualRight;
        DumpIndex++;
    }

    /* --- 4. Compute errors --- */
    LeftE  = (int32_t)DesiredLeft  - actualLeft;
    RightE = (int32_t)DesiredRight - actualRight;

    /* --- 5. Execute selected control law --- */
    switch(Mode){

        /* ---- STOP: coast motors, clear controller state ---- */
        case MC_MODE_STOP:
            LeftDuty      = 0;
            RightDuty     = 0;
            LeftIntegral  = 0;
            RightIntegral = 0;
            Motor_Stop();
            break;

        /* ---- OPEN: duty set externally, just forward it ---- */
        case MC_MODE_OPEN:
            Motor_Forward((uint32_t)LeftDuty, (uint32_t)RightDuty);
            break;

        /* ---- INC: increment/decrement duty by 1 per step ---- */
        case MC_MODE_INC:
            if(LeftE  > 0) LeftDuty++;
            else if(LeftE  < 0) LeftDuty--;
            if(RightE > 0) RightDuty++;
            else if(RightE < 0) RightDuty--;

            LeftDuty  = Clamp(LeftDuty,  MOTORMIN, MOTORMAX);
            RightDuty = Clamp(RightDuty, MOTORMIN, MOTORMAX);
            Motor_Forward((uint32_t)LeftDuty, (uint32_t)RightDuty);
            break;

        /* ---- INT: pure integral controller ---- */
        case MC_MODE_INT:
            /* Accumulate integral */
            LeftIntegral  += LeftE;
            RightIntegral += RightE;

            /* Compute output = Ki * integral */
            LeftDuty  = Ki1 * LeftIntegral  / Ki2;
            RightDuty = Ki1 * RightIntegral / Ki2;

            /* Anti-windup: clamp integral so duty stays in range */
            if(LeftDuty > MOTORMAX){
                LeftDuty     = MOTORMAX;
                LeftIntegral = (int32_t)MOTORMAX * Ki2 / Ki1;
            } else if(LeftDuty < MOTORMIN){
                LeftDuty     = MOTORMIN;
                LeftIntegral = (int32_t)MOTORMIN * Ki2 / Ki1;
            }
            if(RightDuty > MOTORMAX){
                RightDuty     = MOTORMAX;
                RightIntegral = (int32_t)MOTORMAX * Ki2 / Ki1;
            } else if(RightDuty < MOTORMIN){
                RightDuty     = MOTORMIN;
                RightIntegral = (int32_t)MOTORMIN * Ki2 / Ki1;
            }
            Motor_Forward((uint32_t)LeftDuty, (uint32_t)RightDuty);
            break;

        /* ---- PI: proportional + integral ---- */
        case MC_MODE_PI:
        default:
            /* Accumulate integral term */
            LeftIntegral  += LeftE;
            RightIntegral += RightE;

            /* U = Kp*error + Ki*integral */
            LeftDuty  = Kp1 * LeftE  / Kp2 + Ki1 * LeftIntegral  / Ki2;
            RightDuty = Kp1 * RightE / Kp2 + Ki1 * RightIntegral / Ki2;

            /* Anti-windup: clamp integral so duty stays in range */
            if(LeftDuty > MOTORMAX){
                LeftDuty     = MOTORMAX;
                /* back-calculate integral limit */
                LeftIntegral = ((int32_t)MOTORMAX - Kp1 * LeftE / Kp2) * Ki2 / Ki1;
            } else if(LeftDuty < MOTORMIN){
                LeftDuty     = MOTORMIN;
                LeftIntegral = ((int32_t)MOTORMIN - Kp1 * LeftE / Kp2) * Ki2 / Ki1;
            }
            if(RightDuty > MOTORMAX){
                RightDuty     = MOTORMAX;
                RightIntegral = ((int32_t)MOTORMAX - Kp1 * RightE / Kp2) * Ki2 / Ki1;
            } else if(RightDuty < MOTORMIN){
                RightDuty     = MOTORMIN;
                RightIntegral = ((int32_t)MOTORMIN - Kp1 * RightE / Kp2) * Ki2 / Ki1;
            }
            Motor_Forward((uint32_t)LeftDuty, (uint32_t)RightDuty);
            break;
    }

    /* Store actuator outputs for CLI status display */
    LeftU  = LeftDuty;
    RightU = RightDuty;

    /* Increment 10 ms time counter */
    Time++;
}

// -----------------------------------------------------------------------
// Public API
// -----------------------------------------------------------------------

/* MC_init
 * Initialize Motor, Tachometer, and start 10 ms (100 Hz) periodic ISR.
 * Timer2A uses bus clock; period = 80,000,000 / 100 = 800,000 ticks.
 * Priority 2 (lower than tach capture at ~0-1, higher than background).
 */
void MC_init(void)
{
    Motor_Init();
    Tachometer_Init();
    LeftDuty      = MOTORMIN;
    RightDuty     = MOTORMIN;
    LeftIntegral  = 0;
    RightIntegral = 0;
    Time          = 0;
    DumpIndex     = 0;
    memset(DumpLeft,  0, sizeof(DumpLeft));
    memset(DumpRight, 0, sizeof(DumpRight));
    /* 800 000 ticks = 10 ms at 80 MHz; priority 2 */
    Timer2A_Init(ControllerISR, 800000, 2);
}

/* MC_SetDesiredSpeed – set both motors, reset dump and time */
void MC_SetDesiredSpeed(uint32_t newSpeed)
{
    long sr = StartCritical();
    DesiredLeft   = newSpeed;
    DesiredRight  = newSpeed;
    Time          = 0;
    DumpIndex     = 0;
    EndCritical(sr);
}

/* MC_GetDesiredSpeed – returns left desired speed */
uint32_t MC_GetDesiredSpeed(void)
{
    return DesiredLeft;
}

/* Gain setters / getters */
void MC_SetKp1(int32_t kp1){ Kp1 = kp1; }
void MC_SetKp2(int32_t kp2){ if(kp2 != 0) Kp2 = kp2; }
void MC_SetKi1(int32_t ki1){ Ki1 = ki1; }
void MC_SetKi2(int32_t ki2){ if(ki2 != 0) Ki2 = ki2; }

int32_t MC_GetKp1(void){ return Kp1; }
int32_t MC_GetKp2(void){ return Kp2; }
int32_t MC_GetKi1(void){ return Ki1; }
int32_t MC_GetKi2(void){ return Ki2; }

/* Error / output getters */
int32_t MC_GetLeftE (void){ return LeftE;  }
int32_t MC_GetRightE(void){ return RightE; }
int32_t MC_GetLeftU (void){ return LeftU;  }
int32_t MC_GetRightU(void){ return RightU; }

/* Time since last setpoint change (10 ms units) */
uint32_t MC_Time(void){ return Time; }

/* Dump buffer access */
void MC_DumpSpeed(uint32_t *leftspeed, uint32_t *rightspeed)
{
    uint32_t n = DumpIndex;   /* snapshot (may still be filling) */
    if(n > DUMPSIZE) n = DUMPSIZE;
    for(uint32_t i = 0; i < n; i++){
        leftspeed [i] = DumpLeft [i];
        rightspeed[i] = DumpRight[i];
    }
}

uint32_t *MC_DumpLeft (void){ return DumpLeft;  }
uint32_t *MC_DumpRight(void){ return DumpRight; }

// -----------------------------------------------------------------------
// Mode and open-loop duty control  (prototypes declared locally in CLI.c)
// -----------------------------------------------------------------------

void MC_SetMode(uint32_t mode)
{
    long sr = StartCritical();
    /* Reset integrators whenever mode changes */
    LeftIntegral  = 0;
    RightIntegral = 0;
    LeftDuty      = MOTORMIN;
    RightDuty     = MOTORMIN;
    Mode          = mode;
    EndCritical(sr);
}

uint32_t MC_GetMode(void){ return Mode; }

/* Open-loop duty override (used in MC_MODE_OPEN) */
void MC_SetDuty(uint32_t dutyLeft, uint32_t dutyRight)
{
    LeftDuty  = (int32_t)Clamp((int32_t)dutyLeft,  MOTORMIN, MOTORMAX);
    RightDuty = (int32_t)Clamp((int32_t)dutyRight, MOTORMIN, MOTORMAX);
}

/* Separate L/R desired speed (used for straight-line tuning) */
void MC_SetDesiredSpeedLeft (uint32_t s){ DesiredLeft  = s; Time = 0; DumpIndex = 0; }
void MC_SetDesiredSpeedRight(uint32_t s){ DesiredRight = s; Time = 0; DumpIndex = 0; }
