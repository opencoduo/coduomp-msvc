#ifndef SOUND_ALIAS_LOOKUP_C_DECLS
#define SOUND_ALIAS_LOOKUP_C_DECLS
#include "sound_alias_private.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>

enum {
    SOUND_ALIAS_COMPARE_LIMIT = 99999,
    SOUND_ALIAS_INDEX_NONE = 0
};
#endif /* SOUND_ALIAS_LOOKUP_C_DECLS */

#if !defined(SOUND_ALIAS_LOOKUP_C_PIECE) || SOUND_ALIAS_LOOKUP_C_PIECE == 1
/* A literal selector: retail pushes the immediate 0xbf800000 (0x004382e2) and
 * its const .rdata block holds no -1.0f object. */
#define SOUND_ALIAS_STRING_SELECTOR -1.0f

/* CoDUOMP.exe 0x004366b0 and coduo_lnxded 0x0806c8ba implement the same
 * half-open LOD test. */
qboolean Com_ValidateSoundAliasLOD(const snd_alias_t *alias,
                                   float selector)
{
    if (alias->lodMin < 0.0f) {
        return qtrue;
    }

    /* Retail returns qtrue from the negative-selector branch directly
     * (0x004366e1); both failures share the final qfalse. */
    if (selector < 0.0f) {
        if (alias->lodMin <= 0.0f) {
            return qtrue;
        }
    } else if (selector >= alias->lodMin && selector < alias->lodMax) {
        return qtrue;
    }
    return qfalse;
}

/* CoDUOMP.exe 0x00436710 and coduo_lnxded 0x0806c93d walk the same bank hash
 * chain and return the first name/LOD match. */
snd_alias_t *Com_FindSoundAlias(const char *name,
                                sndAliasBank_t bank,
                                float selector)
{
    snd_alias_t *alias;
    int hashIndex;

    if (name == NULL) {
        return NULL;
    }

    hashIndex = Com_HashAliasName(name);
    alias = com_soundAliasGlob.hash[bank][hashIndex];
    while (alias != NULL) {
        if (alias->aliasName != NULL &&
            Q_stricmpn(name, alias->aliasName,
                       SOUND_ALIAS_COMPARE_LIMIT) == 0 &&
            Com_ValidateSoundAliasLOD(alias, selector)) {
            return alias;
        }
        alias = alias->hashNext;
    }

    return NULL;
}
#endif

#if !defined(SOUND_ALIAS_LOOKUP_C_PIECE) || SOUND_ALIAS_LOOKUP_C_PIECE == 2
/* CoDUOMP.exe 0x004382e0..0x004382f4 and coduo_lnxded
 * 0x0806e663..0x0806e6a2. The supporting Mac engine symbol confirms the
 * canonical name. */
const char *Com_SoundAliasString(const char *name, sndAliasBank_t bank)
{
    snd_alias_t *alias;

    alias = Com_FindSoundAlias(name, bank, SOUND_ALIAS_STRING_SELECTOR);
    if (!alias) {
        return NULL;
    }
    return alias->aliasName;
}
#endif

#if !defined(SOUND_ALIAS_LOOKUP_C_PIECE) || SOUND_ALIAS_LOOKUP_C_PIECE == 3
/* CoDUOMP.exe 0x00438560..0x0043857e and coduo_lnxded
 * 0x0806e850..0x0806e89c. Sound handles are one-based; zero and out-of-range
 * values are the null handle. */
snd_alias_t *Com_GetSoundAlias(int32_t soundHandle, sndAliasBank_t bank)
{
    if (soundHandle <= 0 || soundHandle > com_soundAliasGlob.count[bank]) {
        return NULL;
    }

    return &com_soundAliasGlob.aliases[bank][soundHandle - 1];
}

/* CoDUOMP.exe 0x00438580..0x004385ac and coduo_lnxded
 * 0x0806e89c..0x0806e8eb. The original source-level operation is one-based
 * pointer subtraction. MSVC performs signed division by the 0x4c record size;
 * Linux recovers a valid record index through dword division and the modular
 * inverse of 19. Preserve both raw i386 results before the common range check.
 * Native widened records use their actual host stride. */
int32_t Com_SoundAliasIndex(const snd_alias_t *alias, sndAliasBank_t bank)
{
    const uint32_t rawOffset =
        (uint32_t)(uintptr_t)alias -
        (uint32_t)(uintptr_t)com_soundAliasGlob.aliases[bank] +
        (uint32_t)sizeof(*alias);

    const int32_t soundHandle =
        (int32_t)(rawOffset) / (int32_t)sizeof(*alias);

    if (soundHandle <= 0 || soundHandle > com_soundAliasGlob.count[bank]) {
        return SOUND_ALIAS_INDEX_NONE;
    }

    return soundHandle;
}

/* CoDUOMP.exe 0x004385b0..0x004385b7 and coduo_lnxded
 * 0x0806e8eb..0x0806e8fa; canonical name confirmed by the supporting Mac
 * engine symbol. */
int32_t Com_SoundAliasChecksum(sndAliasBank_t bank)
{
    return (int32_t)com_soundAliasGlob.checksum[bank];
}
#endif
