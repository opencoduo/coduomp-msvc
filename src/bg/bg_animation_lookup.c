#include "bg_animation.h"
#include "bg_animation_services.h"
#include "qcommon/q_string.h"

#include <ctype.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    BG_ANIM_HASH_INITIAL_MULTIPLIER = 119,
    BG_STRING_WHOLE_COMPARE_COUNT = 99999
};

/*
 * The original Windows cgame and game functions have the same instruction
 * graph at 0x300011b0 and 0x200011b0. Linux game RVA 0x00019a2c has the same
 * signed-byte hash. No original image calls setlocale. Each CRT tolower result
 * is narrowed to a signed character before multiplication; ASCII uppercase
 * folds and other stored bytes retain their default-context mapping.
 */
int32_t BG_StringHashValue(const char *text)
{
    int32_t index;
    int32_t hash = 0;
    char character;

    for (index = 0; text[index] != '\0'; ++index) {
        character = (char)tolower(text[index]);
        hash += character * (index + BG_ANIM_HASH_INITIAL_MULTIPLIER);
    }

    if (hash == BG_INDEXED_STRING_HASH_UNSET) {
        hash = 0;
    }
    return hash;
}
#ifndef BG_UNIT_PIECES
#include "bg/bg_animation_string_lookup.c"
#endif

