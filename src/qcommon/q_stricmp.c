/* Q_stricmp .. Q_CleanCharacter: retail-order piece of q_string.c; q_string.c includes it in place
 * unless Q_UNIT_PIECES is defined. */
#include "q_string.h"

#include <ctype.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifndef Q_STRING_C_DECLS
#define Q_STRING_C_DECLS

enum {
    Q_STRING_WHOLE_COMPARE_COUNT = 99999,
    Q_STRING_COMPARE_LESS = -1,
    Q_STRING_COMPARE_EQUAL = 0,
    Q_STRING_COMPARE_GREATER = 1,
    Q_STRING_COMPARE_MISMATCH = -1,
    Q_STRING_COMPARE_NULL_INPUT = -1
};

void Com_Error(errorParm_t code, const char *format, ...);
#endif

int32_t Q_stricmp(const char *left, const char *right)
{
    return left && right ? Q_stricmpn(left, right, Q_STRING_WHOLE_COMPARE_COUNT) : Q_STRING_COMPARE_NULL_INPUT;
}

char *Q_strlwr(char *string)
{
    char *cursor;

    /* The period Windows CRT owns the byte case conversion. */
    for (cursor = string; *cursor != '\0'; ++cursor) {
        *cursor = (char)tolower(*cursor);
    }
    return string;
}

char *Q_strupr(char *string)
{
    char *cursor;

    for (cursor = string; *cursor != '\0'; ++cursor) {
        *cursor = (char)toupper(*cursor);
    }
    return string;
}

void Q_strcat(char *destination, int32_t size, const char *source)
{
    const int32_t destinationLength = (int32_t)strlen(destination);

    /* All original bodies use a signed comparison here. */
    if (destinationLength >= size) {
        Com_Error(ERR_FATAL,
                  "\x15" "Q_strcat: already overflowed");
    }

    Q_strncpyz(destination + destinationLength, source,
               size - destinationLength);
}

int32_t Q_DrawStrlen(const char *string)
{
    const char *cursor = string;
    int32_t length = 0;

    while (*cursor != '\0') {
        if (cursor[0] == '^' && cursor[1] != '\0' && cursor[1] != '^' &&
            cursor[1] >= '0' && cursor[1] <= '9') {
            cursor += 2;
        } else {
            ++length;
            ++cursor;
        }
    }

    return length;
}

char *Q_CleanStr(char *string)
{
    char *source = string;
    char *destination = string;
    char character;

    while ((character = *source) != '\0') {
        if (source[0] == '^' && source[1] != '\0' && source[1] != '^' &&
            source[1] >= '0' && source[1] <= '9') {
            ++source;
        } else {
            if (character >= ' ' && character <= '~') {
                *destination++ = character;
            }
        }
        ++source;
    }
    *destination = '\0';
    return string;
}

uint8_t Q_CleanCharacter(uint8_t character)
{
    enum {
        Q_CLEAN_CHARACTER_APOSTROPHE_ALIAS = 146,
        Q_CLEAN_CHARACTER_ASCII_MAX = 127
    };

    if (character == Q_CLEAN_CHARACTER_APOSTROPHE_ALIAS) {
        return (uint8_t)'\'';
    }
    if (character > Q_CLEAN_CHARACTER_ASCII_MAX) {
        return (uint8_t)'.';
    }
    return character;
}
