// -------------------------------------------------
// CLI.c
//
// UART0 Command Line Interface for the Lab 8 motor controller.
// Non-blocking: CLI_Process() must be called from the main loop.
//
// Author:      Daniel Valvano
// Date:        May 23, 2014
// Modified by: Mark McDermott, Jonathan Valvano
// Date:        Jan 12, 2025
//-------------------------------------------------
//
// U0Rx connected to PA0
// U0Tx connected to PA1
//
// Supported commands (type 'help' to see list):
//   help                – print command list
//   status              – print current system status
//   mode stop           – stop motors
//   mode open           – open-loop (set duty with 'duty' command)
//   mode inc            – incremental controller
//   mode i              – integral controller
//   mode pi             – PI controller
//   setrpm  <rpm>       – set both motors desired speed in RPM
//   setlrpm <rpm>       – set left  motor desired speed in RPM
//   setrrpm <rpm>       – set right motor desired speed in RPM
//   kp <num> <den>      – set Kp = num/den  (e.g. kp 1 10)
//   ki <num> <den>      – set Ki = num/den  (e.g. ki 1 100)
//   duty <L> <R>        – open-loop duty counts (MOTORMIN..MOTORMAX)
//   dump                – print all logged speed-vs-time samples
//
// All RPM values entered/displayed are in whole RPM.
// Internally speeds are stored in 0.1 RPM units (*10).

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "../inc/UART0int.h"
#include "../inc/tm4c123gh6pm.h"
#include "../inc/MotorControl.h"
#include "../inc/Tachometer.h"
#include "../inc/Motor.h"
#include "CLI.h"

// -----------------------------------------------------------------------
// Forward declarations for extra MC functions defined in MotorControl.c
// (not in the given MotorControl.h; declared here to avoid extern spread)
// -----------------------------------------------------------------------
void     MC_SetMode(uint32_t mode);
uint32_t MC_GetMode(void);
void     MC_SetDuty(uint32_t dutyLeft, uint32_t dutyRight);
void     MC_SetDesiredSpeedLeft (uint32_t s);
void     MC_SetDesiredSpeedRight(uint32_t s);

// -----------------------------------------------------------------------
// Mode name strings (for status display)
// -----------------------------------------------------------------------
static const char *ModeNames[] = {"STOP","OPEN","INC","INT","PI"};

// -----------------------------------------------------------------------
// CLI line buffer
// -----------------------------------------------------------------------
#define CLI_BUF_LEN 64
static char LineBuf[CLI_BUF_LEN];
static uint32_t BufIdx = 0;

// -----------------------------------------------------------------------
// Helpers
// -----------------------------------------------------------------------

static void CLI_OutString(const char *s)
{
    UART_OutString((char *)s);
}

static void CLI_OutUDec(uint32_t n)
{
    UART_OutUDec(n);
}

static void CLI_OutSDec(int32_t n)
{
    UART_OutSDec((long)n);
}

static void CLI_NewLine(void)
{
    UART_OutChar('\r');
    UART_OutChar('\n');
}

// -----------------------------------------------------------------------
// CLI_PrintHelp
// -----------------------------------------------------------------------
static void CLI_PrintHelp(void)
{
    CLI_OutString("\r\n--- Lab8 Motor Controller Commands ---\r\n");
    CLI_OutString("  help                print this list\r\n");
    CLI_OutString("  status              current system status\r\n");
    CLI_OutString("  mode stop|open|inc|i|pi\r\n");
    CLI_OutString("  setrpm  <rpm>       set both motors (whole RPM)\r\n");
    CLI_OutString("  setlrpm <rpm>       set left  motor (whole RPM)\r\n");
    CLI_OutString("  setrrpm <rpm>       set right motor (whole RPM)\r\n");
    CLI_OutString("  kp <num> <den>      Kp = num/den\r\n");
    CLI_OutString("  ki <num> <den>      Ki = num/den\r\n");
    CLI_OutString("  duty <L> <R>        open-loop duty counts\r\n");
    CLI_OutString("  dump                print speed log\r\n");
    CLI_OutString("> ");
}

// -----------------------------------------------------------------------
// CLI_SystemStatus  (public – called from main loop)
// -----------------------------------------------------------------------
void CLI_SystemStatus(void)
{
    uint32_t modeIdx = MC_GetMode();
    if(modeIdx > 4) modeIdx = 4;

    int32_t leftRpm  = Tachometer_GetLeftrpm();
    int32_t rightRpm = Tachometer_GetRightrpm();
    uint32_t desiredRpm = MC_GetDesiredSpeed() / 10; /* 0.1 rpm → rpm */

    CLI_NewLine();
    CLI_OutString("Mode    : "); CLI_OutString(ModeNames[modeIdx]); CLI_NewLine();
    CLI_OutString("Desired : "); CLI_OutUDec(desiredRpm);  CLI_OutString(" RPM"); CLI_NewLine();
    CLI_OutString("Left    : "); CLI_OutUDec((uint32_t)(leftRpm  / 10)); CLI_OutString(" RPM"); CLI_NewLine();
    CLI_OutString("Right   : "); CLI_OutUDec((uint32_t)(rightRpm / 10)); CLI_OutString(" RPM"); CLI_NewLine();
    CLI_OutString("LeftE   : "); CLI_OutSDec(MC_GetLeftE());  CLI_OutString(" (0.1RPM)"); CLI_NewLine();
    CLI_OutString("RightE  : "); CLI_OutSDec(MC_GetRightE()); CLI_OutString(" (0.1RPM)"); CLI_NewLine();
    CLI_OutString("LeftU   : "); CLI_OutSDec(MC_GetLeftU());  CLI_OutString(" (duty cnt)"); CLI_NewLine();
    CLI_OutString("RightU  : "); CLI_OutSDec(MC_GetRightU()); CLI_OutString(" (duty cnt)"); CLI_NewLine();
    CLI_OutString("Kp      : "); CLI_OutSDec(MC_GetKp1()); CLI_OutString("/"); CLI_OutSDec(MC_GetKp2()); CLI_NewLine();
    CLI_OutString("Ki      : "); CLI_OutSDec(MC_GetKi1()); CLI_OutString("/"); CLI_OutSDec(MC_GetKi2()); CLI_NewLine();
    CLI_OutString("Time    : "); CLI_OutUDec(MC_Time()); CLI_OutString(" x10ms"); CLI_NewLine();
}

// -----------------------------------------------------------------------
// CLI_ExecuteLine  – parse and execute one null-terminated command line
// -----------------------------------------------------------------------
static void CLI_ExecuteLine(char *line)
{
    /* Skip leading spaces */
    while(*line == ' ') line++;

    /* Tokenise: command word */
    char *cmd = strtok(line, " \t");
    if(cmd == NULL) return;

    /* Convert command to lowercase in-place */
    for(char *p = cmd; *p; p++){
        if(*p >= 'A' && *p <= 'Z') *p += 32;
    }

    /* ---- help ---- */
    if(strcmp(cmd, "help") == 0){
        CLI_PrintHelp();
        return;
    }

    /* ---- status ---- */
    if(strcmp(cmd, "status") == 0){
        CLI_SystemStatus();
        CLI_OutString("> ");
        return;
    }

    /* ---- mode ---- */
    if(strcmp(cmd, "mode") == 0){
        char *arg = strtok(NULL, " \t");
        if(arg == NULL){
            CLI_OutString("\r\nmode needs: stop|open|inc|i|pi\r\n> ");
            return;
        }
        /* lowercase arg */
        for(char *p = arg; *p; p++){
            if(*p >= 'A' && *p <= 'Z') *p += 32;
        }
        if     (strcmp(arg,"stop") == 0){ MC_SetMode(0); CLI_OutString("\r\nMode: STOP\r\n> "); }
        else if(strcmp(arg,"open") == 0){ MC_SetMode(1); CLI_OutString("\r\nMode: OPEN\r\n> "); }
        else if(strcmp(arg,"inc")  == 0){ MC_SetMode(2); CLI_OutString("\r\nMode: INC\r\n> ");  }
        else if(strcmp(arg,"i")    == 0){ MC_SetMode(3); CLI_OutString("\r\nMode: INT\r\n> ");  }
        else if(strcmp(arg,"pi")   == 0){ MC_SetMode(4); CLI_OutString("\r\nMode: PI\r\n> ");   }
        else { CLI_OutString("\r\nUnknown mode\r\n> "); }
        return;
    }

    /* ---- setrpm <rpm> ---- */
    if(strcmp(cmd, "setrpm") == 0){
        char *arg = strtok(NULL, " \t");
        if(arg){
            uint32_t rpm = (uint32_t)atoi(arg);
            MC_SetDesiredSpeed(rpm * 10);   /* convert to 0.1 RPM */
            CLI_OutString("\r\nSet RPM: "); CLI_OutUDec(rpm); CLI_NewLine();
        }
        CLI_OutString("> ");
        return;
    }

    /* ---- setlrpm <rpm> ---- */
    if(strcmp(cmd, "setlrpm") == 0){
        char *arg = strtok(NULL, " \t");
        if(arg){
            uint32_t rpm = (uint32_t)atoi(arg);
            MC_SetDesiredSpeedLeft(rpm * 10);
            CLI_OutString("\r\nLeft RPM: "); CLI_OutUDec(rpm); CLI_NewLine();
        }
        CLI_OutString("> ");
        return;
    }

    /* ---- setrrpm <rpm> ---- */
    if(strcmp(cmd, "setrrpm") == 0){
        char *arg = strtok(NULL, " \t");
        if(arg){
            uint32_t rpm = (uint32_t)atoi(arg);
            MC_SetDesiredSpeedRight(rpm * 10);
            CLI_OutString("\r\nRight RPM: "); CLI_OutUDec(rpm); CLI_NewLine();
        }
        CLI_OutString("> ");
        return;
    }

    /* ---- kp <num> <den> ---- */
    if(strcmp(cmd, "kp") == 0){
        char *a1 = strtok(NULL, " \t");
        char *a2 = strtok(NULL, " \t");
        if(a1 && a2){
            MC_SetKp1(atoi(a1));
            MC_SetKp2(atoi(a2));
            CLI_OutString("\r\nKp = "); CLI_OutSDec(MC_GetKp1());
            CLI_OutString("/"); CLI_OutSDec(MC_GetKp2()); CLI_NewLine();
        } else {
            CLI_OutString("\r\nUsage: kp <num> <den>\r\n");
        }
        CLI_OutString("> ");
        return;
    }

    /* ---- ki <num> <den> ---- */
    if(strcmp(cmd, "ki") == 0){
        char *a1 = strtok(NULL, " \t");
        char *a2 = strtok(NULL, " \t");
        if(a1 && a2){
            MC_SetKi1(atoi(a1));
            MC_SetKi2(atoi(a2));
            CLI_OutString("\r\nKi = "); CLI_OutSDec(MC_GetKi1());
            CLI_OutString("/"); CLI_OutSDec(MC_GetKi2()); CLI_NewLine();
        } else {
            CLI_OutString("\r\nUsage: ki <num> <den>\r\n");
        }
        CLI_OutString("> ");
        return;
    }

    /* ---- duty <L> <R> ---- */
    if(strcmp(cmd, "duty") == 0){
        char *a1 = strtok(NULL, " \t");
        char *a2 = strtok(NULL, " \t");
        if(a1 && a2){
            uint32_t dL = (uint32_t)atoi(a1);
            uint32_t dR = (uint32_t)atoi(a2);
            MC_SetMode(1);          /* switch to open-loop */
            MC_SetDuty(dL, dR);
            CLI_OutString("\r\nDuty L="); CLI_OutUDec(dL);
            CLI_OutString(" R="); CLI_OutUDec(dR); CLI_NewLine();
        } else {
            CLI_OutString("\r\nUsage: duty <L> <R>\r\n");
        }
        CLI_OutString("> ");
        return;
    }

    /* ---- dump ---- */
    if(strcmp(cmd, "dump") == 0){
        uint32_t *pL = MC_DumpLeft();
        uint32_t *pR = MC_DumpRight();
        CLI_OutString("\r\n t(ms), Left(0.1RPM), Right(0.1RPM)\r\n");
        for(uint32_t i = 0; i < DUMPSIZE; i++){
            CLI_OutUDec(i * 10);          /* time in ms (10 ms per sample) */
            CLI_OutString(",");
            CLI_OutUDec(pL[i]);
            CLI_OutString(",");
            CLI_OutUDec(pR[i]);
            CLI_NewLine();
        }
        CLI_OutString("> ");
        return;
    }

    /* ---- unknown ---- */
    CLI_OutString("\r\nUnknown command. Type 'help'.\r\n> ");
}

// -----------------------------------------------------------------------
// CLI_Init  – configure UART0 at 115 200 baud (80 MHz bus clock)
// -----------------------------------------------------------------------
void CLI_Init(void)
{
    UART_Init();    /* UART0, 115200 8N1, PA0=Rx PA1=Tx */
    BufIdx = 0;
    CLI_OutString("\r\nLab8 Motor Controller - type 'help'\r\n> ");
}

// -----------------------------------------------------------------------
// CLI_Process  – non-blocking; call repeatedly from main loop
// -----------------------------------------------------------------------
void CLI_Process(void)
{
    char c = UART_InCharNonBlock();
    if(c == 0) return;   /* nothing available */

    /* Backspace: erase last character */
    if(c == '\b' || c == 0x7F){
        if(BufIdx > 0){
            BufIdx--;
            UART_OutChar('\b');
            UART_OutChar(' ');
            UART_OutChar('\b');
        }
        return;
    }

    /* Enter: execute command */
    if(c == '\r' || c == '\n'){
        UART_OutChar('\r');
        UART_OutChar('\n');
        LineBuf[BufIdx] = '\0';
        BufIdx = 0;
        if(LineBuf[0] != '\0'){
            CLI_ExecuteLine(LineBuf);
        } else {
            CLI_OutString("> ");
        }
        return;
    }

    /* Ctrl-C: abort current line */
    if(c == 0x03){
        BufIdx = 0;
        CLI_OutString("^C\r\n> ");
        return;
    }

    /* Printable character: buffer it and echo */
    if(c >= 0x20 && c < 0x7F && BufIdx < (CLI_BUF_LEN - 1)){
        LineBuf[BufIdx++] = c;
        UART_OutChar(c);
    }
}
