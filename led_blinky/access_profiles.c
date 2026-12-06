#include "access_profiles.h"

#include <string.h>

static const struct
{
    const char *code;
    access_profile_t profile;
} s_profiles[] = {
    {"0417", {"Ana", "Perez", "Estudiante"}},
    {"1735", {"Luis", "Nunez", "Docente"}},
    {"B0862", {"Marta", "Diaz", "Tecnica"}},
    {"4C501", {"Joel", "Reyes", "Administrativo"}},
    {"67D24A", {"Eva", "Ramos", "Visitante"}},
};

const access_profile_t *AccessProfiles_Find(const char *code)
{
    for (size_t i = 0U; i < sizeof(s_profiles) / sizeof(s_profiles[0]); ++i)
    {
        if (strcmp(code, s_profiles[i].code) == 0)
        {
            return &s_profiles[i].profile;
        }
    }
    return NULL;
}
