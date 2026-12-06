#include "threshold_filter.h"

enum
{
    AdcMax = 4095U,
    MinimumThresholdMm = 50U,
    MaximumThresholdMm = 300U,
};

bool ThresholdFilter_Add(threshold_filter_t *filter, uint16_t raw, threshold_reading_t *reading)
{
    filter->sum -= filter->samples[filter->next];
    filter->samples[filter->next] = raw;
    filter->sum += raw;
    filter->next = (filter->next + 1U) % ThresholdWindowSize;

    if (filter->count < ThresholdWindowSize)
    {
        ++filter->count;
        if (filter->count < ThresholdWindowSize)
        {
            return false;
        }
    }

    const uint32_t fullScaleSum = (uint32_t)ThresholdWindowSize * AdcMax;
    const uint32_t spanMm = MaximumThresholdMm - MinimumThresholdMm;
    reading->averageRaw = (uint16_t)((filter->sum + ThresholdWindowSize / 2U) / ThresholdWindowSize);

    /* Scale the sum directly so the displayed ADC average does not add a rounding step. */
    reading->thresholdMm =
        (uint16_t)(MinimumThresholdMm + (filter->sum * spanMm + fullScaleSum / 2U) / fullScaleSum);
    return true;
}
