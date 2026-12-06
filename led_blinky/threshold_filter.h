#ifndef THRESHOLD_FILTER_H
#define THRESHOLD_FILTER_H

#include <stdbool.h>
#include <stdint.h>

enum { ThresholdWindowSize = 8U };

typedef struct
{
    uint16_t samples[ThresholdWindowSize];
    uint32_t sum;
    uint8_t next;
    uint8_t count;
} threshold_filter_t;

typedef struct
{
    uint16_t averageRaw;
    uint16_t thresholdMm;
} threshold_reading_t;

/* Start with a zero-initialized filter. Feed 12-bit ADC readings (0–4095).
 * Returns true once the last eight samples form a complete window. */
bool ThresholdFilter_Add(threshold_filter_t *filter, uint16_t raw, threshold_reading_t *reading);

#endif
