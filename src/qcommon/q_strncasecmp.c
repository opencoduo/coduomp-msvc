/* Q_strncasecmp, Q_strcasecmp: retail-order piece of q_string.c; q_string.c includes it in place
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

int32_t Q_strncasecmp(const char *left, const char *right, int32_t count)
{
    int32_t leftCharacter;
    int32_t rightCharacter;

    do {
        leftCharacter = (int32_t)(signed char)*left++;
        rightCharacter = (int32_t)(signed char)*right++;
        if (count-- == 0) {
            return Q_STRING_COMPARE_EQUAL;
        }

        if (leftCharacter != rightCharacter) {
#ifdef Q_UNIT_PIECES
            /* The module units lower through Q_islower, as the Mac game's
             * Q_strncasecmp does (same code, inlined). The standalone engine
             * build keeps the open-coded test. */
            if (Q_islower(leftCharacter)) {
                leftCharacter -= 'a' - 'A';
            }
            if (Q_islower(rightCharacter)) {
                rightCharacter -= 'a' - 'A';
            }
#else
            if (leftCharacter >= 'a' && leftCharacter <= 'z') {
                leftCharacter -= 'a' - 'A';
            }
            if (rightCharacter >= 'a' && rightCharacter <= 'z') {
                rightCharacter -= 'a' - 'A';
            }
#endif
            if (leftCharacter != rightCharacter) {
                return Q_STRING_COMPARE_MISMATCH;
            }
        }
    } while (leftCharacter != '\0');
    return Q_STRING_COMPARE_EQUAL;
}

int32_t Q_strcasecmp(const char *left, const char *right)
{
    return Q_strncasecmp(left, right, Q_STRING_WHOLE_COMPARE_COUNT);
}
