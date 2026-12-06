#include "access_lockout.h"

enum { LockoutMs = 30000U, MillisecondsPerSecond = 1000U };

bool AccessLockout_RecordFailure(access_lockout_t *lockout, uint32_t nowMs)
{
    if (lockout->failures >= AccessAttemptLimit)
    {
        return false;
    }
    ++lockout->failures;
    if (lockout->failures == AccessAttemptLimit)
    {
        lockout->startedMs = nowMs;
        return true;
    }
    return false;
}

uint32_t AccessLockout_RemainingMs(const access_lockout_t *lockout, uint32_t nowMs)
{
    const uint32_t elapsed = nowMs - lockout->startedMs;
    if (lockout->failures < AccessAttemptLimit || elapsed >= LockoutMs)
    {
        return 0U;
    }
    return LockoutMs - elapsed;
}

unsigned AccessLockout_RemainingSeconds(const access_lockout_t *lockout, uint32_t nowMs)
{
    return (unsigned)((AccessLockout_RemainingMs(lockout, nowMs) + MillisecondsPerSecond - 1U) / MillisecondsPerSecond);
}

bool AccessLockout_Expire(access_lockout_t *lockout, uint32_t nowMs)
{
    if (lockout->failures == AccessAttemptLimit && AccessLockout_RemainingMs(lockout, nowMs) == 0U)
    {
        *lockout = (access_lockout_t){0};
        return true;
    }
    return false;
}
