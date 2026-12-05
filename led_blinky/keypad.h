#ifndef KEYPAD_H
#define KEYPAD_H

#include <stdint.h>

void Keypad_Init(void);

/* Call from the main loop. Returns a key once per press, or '\0'. */
char Keypad_Poll(uint32_t nowMs);

#endif
