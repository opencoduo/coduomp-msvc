/* BG_AnimationIndexForString, BG_AnimationForString, BG_IndexForString: the retail unit piece split from bg_animation_lookup.c; bg_animation_lookup.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_animation.h"
#include "bg_animation_services.h"
#include "qcommon/q_string.h"

#include <ctype.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * Original Windows bodies: cgame 0x300012a0, game 0x20001290. Linux game RVA
 * 0x00019b3b has the same two-mode lookup/registration behavior. The apparent
 * module difference is only how Scr_FindAnim reaches its owner: cgame invokes
 * the script-import slot and game invokes its script-import wrapper.
 */
int32_t BG_AnimationIndexForString(const char *name)
{
    if (bgRuntimeAnimations == NULL) {
        int32_t hash = BG_StringHashValue(name);
        int32_t index;
        bg_static_animation_t *animation = bgAnimStaticTable->entries;

        for (index = 0; index < bgAnimStaticTable->entryCount; ++index, ++animation) {
            if (hash == animation->hash && Q_stricmp(name, animation->name) == 0) {
                return index;
            }
        }

        BG_AnimParseError(
            "BG_AnimationIndexForString: unknown player animation '%s'", name);
    } else {
        int32_t hash = BG_StringHashValue(name);
        int32_t index;
        bg_runtime_animation_t *animation = bgRuntimeAnimations;

        for (index = 0; index < *bgRuntimeAnimationCount; ++index, ++animation) {
            /* The Windows TEST of the name cursor cannot fail for an entry reached
             * from a non-NULL array base; the field is an inline array in the
             * recovered type. Q_stricmp supplies the test when MSVC inlines it. */
            if (hash == animation->hash && Q_stricmp(name, animation->name) == 0) {
                return index;
            }
        }
        animation = &bgRuntimeAnimations[*bgRuntimeAnimationCount];
        Scr_FindAnim("multiplayer", name, &animation->anim);
        strcpy(animation->name, name);
        animation->hash = hash;
        ++*bgRuntimeAnimationCount;
        return *bgRuntimeAnimationCount - 1;
    }
    return -1;
}

/*
 * Original Windows bodies: cgame 0x300013b0, game 0x200013a0. Linux game RVA
 * 0x00019ccb agrees on lookup order, error level/string, and NULL fallback.
 */
bg_static_animation_t *BG_AnimationForString(const char *name)
{
    const int32_t hash = BG_StringHashValue(name);
    int32_t index;
    bg_static_animation_t *animation = bgAnimStaticTable->entries;

    for (index = 0; index < bgAnimStaticTable->entryCount; ++index, ++animation) {
        if (hash == animation->hash && Q_stricmp(name, animation->name) == 0) {
            return animation;
        }
    }

    Com_Error(ERR_DROP, "\x15" "BG_AnimationForString: unknown player animation '%s'", name);
    return NULL;
}

/*
 * Original Windows bodies: cgame 0x30001420, game 0x20001410. Their table
 * stride, lazy hash fill, hash gate, case-insensitive confirmation, missing
 * diagnostic, and return paths agree. Linux game RVA 0x00019d71 has the same
 * behavior. The Linux ELF signature supplies the canonical argument order.
 */
int32_t BG_IndexForString(const char *name, bg_indexed_string_t *strings,
                          qboolean allowMissing)
{
    const int32_t hash = BG_StringHashValue(name);
    int32_t index;

    for (index = 0; strings->name != NULL; ++index, ++strings) {
        if (strings->hash == BG_INDEXED_STRING_HASH_UNSET) {
            strings->hash = BG_StringHashValue(strings->name);
        }

        if (hash == strings->hash && Q_stricmp(name, strings->name) == 0) {
            return index;
        }
    }

    if (!allowMissing) {
        BG_AnimParseError("BG_IndexForString: unknown token '%s'", name);
    }
    return -1;
}
