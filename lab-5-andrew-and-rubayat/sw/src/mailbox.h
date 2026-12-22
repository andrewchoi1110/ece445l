// File **********mailbox.h***********
// Programs to implement a communication mailbox
// Spring 2025

#ifndef MAILBOX_H
#define MAILBOX_H

#include <stdint.h>

// Call once at startup
void Mailbox_Init(void);

void Mailbox_Send(uint32_t song);

// Consumer: if new song available, copy into *song and clear flag
// returns 1 if new message received, else 0
uint32_t Mailbox_Recv(uint32_t *song);

#endif