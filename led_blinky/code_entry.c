#include "code_entry.h"

code_entry_event_t CodeEntry_HandleKey(code_entry_t *entry, char key)
{
    if (key == '#')
    {
        return entry->length == 0U ? CodeEntryUnchanged : CodeEntryConfirmed;
    }
    if (key == '*')
    {
        if (entry->length == 0U)
        {
            return CodeEntryUnchanged;
        }
        --entry->length;
    }
    else if ((key >= '0' && key <= '9') || (key >= 'A' && key <= 'D'))
    {
        if (entry->length == CodeEntryCapacity)
        {
            return CodeEntryFull;
        }
        entry->value[entry->length++] = key;
    }
    else
    {
        return CodeEntryUnchanged;
    }

    entry->value[entry->length] = '\0';
    return CodeEntryEdited;
}

void CodeEntry_Clear(code_entry_t *entry)
{
    *entry = (code_entry_t){0};
}
