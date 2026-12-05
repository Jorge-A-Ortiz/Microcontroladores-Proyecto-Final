#ifndef LCD_H
#define LCD_H

#include <stdint.h>

typedef enum
{
    LcdPending,
    LcdReady,
    LcdFailed,
} lcd_status_t;

void Lcd_Init(uint32_t nowMs);

/* Queues two lines, padded or truncated to the display's 16 columns. */
void Lcd_SetLines(const char *first, const char *second);

/* Advances asynchronous initialization and writes. Call from the main loop. */
lcd_status_t Lcd_Poll(uint32_t nowMs);

#endif
