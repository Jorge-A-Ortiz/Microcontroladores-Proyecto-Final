#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include <stdbool.h>
#include <stdint.h>

void Ultrasonic_Init(void);

/* Services the 80 ms measurement cycle. A new result has width 0 on timeout. */
bool Ultrasonic_Poll(uint32_t nowMs, uint32_t *widthUs);
uint32_t Ultrasonic_DistanceMm(uint32_t widthUs, int32_t temperatureMilliC);

#endif
