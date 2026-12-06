#ifndef POTENTIOMETER_H
#define POTENTIOMETER_H

#include <stdbool.h>
#include <stdint.h>

bool Potentiometer_Init(void);

/* Schedules a conversion every 20 ms and returns each new 12-bit sample. */
bool Potentiometer_Poll(uint32_t nowMs, uint16_t *sample);

#endif
