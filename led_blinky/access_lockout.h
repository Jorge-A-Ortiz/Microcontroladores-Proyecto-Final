#ifndef ACCESS_LOCKOUT_H
#define ACCESS_LOCKOUT_H

#include <stdbool.h>
#include <stdint.h>

enum { AccessAttemptLimit = 5U };

typedef struct
{
    uint32_t startedMs;
    unsigned failures;
} access_lockout_t;

/* Records a rejected confirmation. Returns true when a new lockout starts. */
bool AccessLockout_RecordFailure(access_lockout_t *lockout, uint32_t nowMs);
uint32_t AccessLockout_RemainingMs(const access_lockout_t *lockout, uint32_t nowMs);
unsigned AccessLockout_RemainingSeconds(const access_lockout_t *lockout, uint32_t nowMs);
bool AccessLockout_Expire(access_lockout_t *lockout, uint32_t nowMs);

#endif
