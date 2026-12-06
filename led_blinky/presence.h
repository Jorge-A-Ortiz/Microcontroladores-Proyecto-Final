#ifndef PRESENCE_H
#define PRESENCE_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    PresenceUnknown,
    PresenceDetected,
    PresenceClear,
} presence_state_t;

typedef struct
{
    presence_state_t confirmed;
    presence_state_t candidate;
    uint32_t candidateDistanceMm;
} presence_detector_t;

/* Zero-initialize the detector before use. Invalid samples preserve the confirmed state. */
presence_state_t Presence_Update(presence_detector_t *detector, bool valid,
                                 uint32_t distanceMm, uint16_t thresholdMm);

#endif
