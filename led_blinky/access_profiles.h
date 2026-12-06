#ifndef ACCESS_PROFILES_H
#define ACCESS_PROFILES_H

typedef struct
{
    const char *firstName;
    const char *lastName;
    const char *occupation;
} access_profile_t;

/* Returns the matching profile, or null if the code is not registered. */
const access_profile_t *AccessProfiles_Find(const char *code);

#endif
