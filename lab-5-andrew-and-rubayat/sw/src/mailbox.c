// File **********mailbox.c***********
// Communication mailbox
// Spring 2025

#include <stdint.h>
#include "mailbox.h"

void DisableInterrupts(void);
void EnableInterrupts(void);

static volatile uint32_t message;      // latest message
static volatile uint8_t  messageReady; // 1 = unread message available

void Mailbox_Init(void){
  message = 0;
  messageReady = 0;
}

void Mailbox_Send(uint32_t song){
  DisableInterrupts();
  message = song;
  messageReady = 1;
  EnableInterrupts();
}

uint32_t Mailbox_Recv(uint32_t *song){
  uint32_t got = 0;

  DisableInterrupts();
  if(messageReady){
    *song = message;
    messageReady = 0;   
    got = 1;
  }
  EnableInterrupts();

  return got;
}