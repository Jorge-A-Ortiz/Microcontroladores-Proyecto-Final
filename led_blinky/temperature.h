#ifndef TEMPERATURE_H
#define TEMPERATURE_H

#include <stdint.h>

typedef enum
{
    TemperaturePending,
    TemperatureSample,
    TemperatureError,
} temperature_event_t;

void Temperature_Init(void);
temperature_event_t Temperature_Poll(uint32_t nowMs, int32_t *milliC);

#endif
