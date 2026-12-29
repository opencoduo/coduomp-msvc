#include "../client_recovered.h"

#include <stddef.h>
#include "reference_static_assert.h"

// Offset guards proving the original i386 cgVoiceChatTable_t layout used below.
REFERENCE_STATIC_ASSERT(cg_picksoundalias_6, offsetof(cgVoiceChatTable_t, entryCount) == 0x44); /* "cgVoiceChatTable_t.entryCount at +0x44" */
REFERENCE_STATIC_ASSERT(cg_picksoundalias_8, offsetof(cgVoiceChatTable_t, entries) == 0x48); /* "cgVoiceChatTable_t.entries at +0x48" */
REFERENCE_STATIC_ASSERT(cg_picksoundalias_10, offsetof(cgVoiceChatEntry_t, variantCount) == 0x40); /* "cgVoiceChatEntry_t.variantCount at +0x40" */
REFERENCE_STATIC_ASSERT(cg_picksoundalias_12, offsetof(cgVoiceChatEntry_t, sounds) == 0x44); /* "cgVoiceChatEntry_t.sounds at +0x44" */
REFERENCE_STATIC_ASSERT(cg_picksoundalias_14, offsetof(cgVoiceChatEntry_t, text) == 0x144); /* "cgVoiceChatEntry_t.text at +0x144" */
REFERENCE_STATIC_ASSERT(cg_picksoundalias_16, offsetof(cgVoiceChatEntry_t, icons) == 0x1144); /* "cgVoiceChatEntry_t.icons at +0x1144" */
REFERENCE_STATIC_ASSERT(cg_picksoundalias_18, sizeof(cgVoiceChatEntry_t) == 0x1244); /* "cgVoiceChatEntry_t stride 0x1244" */

// Source: uo_cgame_mp_x86.dll 0x30039f10..0x30039fb4
//
// CG_GetVoiceChat - client sound-alias picker.
//
// Behavior: linearly scan the passed per-locale alias table for the entry whose
// name case-insensitively matches `name`; on a hit, pick one of that entry's
// variants at random and return the picked variant's data through the three
// output pointers, returning qtrue. If no entry matches, return qfalse with the
// outputs untouched.
// That is the CoD trap_Com_PickSoundAlias(name, out)
// role on the client's own fat alias table, not a menu initializer.
//
//   0x3005b879 rand        (15-bit CRT-domain sample)
//               - rejects "SP_light".
//   0x3006be3c Q_rint      (round float in ST0 to int, already named in header)
//               - rejects "SP_sound_blend".
//
// ABI: the alias-table base arrives in EBX (an implicit register parameter the
// caller loads with 0x3016a9e0 or 0x301b3b28 at 0x3003a292/0x3003a2a2). The four
// named arguments below are the __cdecl stack arguments (caller cleans 0x10).
// The prologue saves ECX/EBP/ESI/EDI; EBX is neither saved nor restored here,
// confirming it is a caller-owned input, not a local.

#include <stdlib.h>

/* 0x30039f63: rand() scaled by the binary32 reciprocal 1/32768. */
#define CG_VOICE_CHAT_RANDOM_DIVISOR 32768.0f

qboolean CG_GetVoiceChat(cgVoiceChatTable_t *table,
                           const char *name,
                           const char **outSoundName,
                           qhandle_t *outIcon,
                           const char **outText)
{
    int i, rnd;

    for (i = 0; i < table->entryCount; i++) {
        /* 0x30039f24/0x30039f28: the inlined Q_stricmp null guards. */
        if (!Q_stricmp(name, table->entries[i].name)) {
            rnd = table->entries[i].variantCount * (rand() / CG_VOICE_CHAT_RANDOM_DIVISOR);
            *outSoundName = table->entries[i].sounds[rnd];
            *outIcon = table->entries[i].icons[rnd];
            *outText = table->entries[i].text[rnd];
            return qtrue;
        }
    }
    return qfalse;
}
