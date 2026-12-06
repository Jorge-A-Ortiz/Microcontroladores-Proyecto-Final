#include "presence.h"

enum { HysteresisMm = 30U };

static presence_state_t Classify(uint32_t distanceMm, uint16_t thresholdMm)
{
    if (distanceMm <= thresholdMm)
    {
        return PresenceDetected;
    }
    if (distanceMm > (uint32_t)thresholdMm + HysteresisMm)
    {
        return PresenceClear;
    }
    return PresenceUnknown;
}

presence_state_t Presence_Update(presence_detector_t *detector, bool valid,
                                 uint32_t distanceMm, uint16_t thresholdMm)
{
    const presence_state_t sample = valid ? Classify(distanceMm, thresholdMm) : PresenceUnknown;
    if (sample == PresenceUnknown || sample == detector->confirmed)
    {
        detector->candidate = PresenceUnknown;
    }
    else if (sample == detector->candidate &&
             Classify(detector->candidateDistanceMm, thresholdMm) == sample)
    {
        detector->confirmed = sample;
        detector->candidate = PresenceUnknown;
    }
    else
    {
        detector->candidate = sample;
        detector->candidateDistanceMm = distanceMm;
    }

    return detector->confirmed;
}
