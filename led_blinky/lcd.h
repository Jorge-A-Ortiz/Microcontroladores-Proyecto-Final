#ifndef LCD_H
#define LCD_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    LcdPending,
    LcdReady,
    LcdFailed,
} lcd_status_t;

enum { LcdColumns = 16U };

/* Returns the last fully written frame and its revision. */
uint32_t Lcd_GetVisibleLines(char lines[2][LcdColumns]);

void Lcd_Init(uint32_t nowMs);

/* Queues two lines, padded or truncated to the display's 16 columns. */
void Lcd_SetLines(const char *first, const char *second);

/* Shows the pause notice while retaining the requested lines. */
void Lcd_SetPaused(bool paused);

/* Advances asynchronous initialization and writes. Call from the main loop. */
lcd_status_t Lcd_Poll(uint32_t nowMs);

#endif
