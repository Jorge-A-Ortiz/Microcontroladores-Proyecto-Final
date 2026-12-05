#ifndef CODE_ENTRY_H
#define CODE_ENTRY_H

#include <stdint.h>

enum { CodeEntryCapacity = 6U };

typedef struct
{
    char value[CodeEntryCapacity + 1U];
    uint8_t length;
} code_entry_t;

typedef enum
{
    CodeEntryUnchanged,
    CodeEntryEdited,
    CodeEntryFull,
    CodeEntryConfirmed,
} code_entry_event_t;

/* On confirmation, the caller can read the entry before clearing it. */
code_entry_event_t CodeEntry_HandleKey(code_entry_t *entry, char key);
void CodeEntry_Clear(code_entry_t *entry);

#endif
