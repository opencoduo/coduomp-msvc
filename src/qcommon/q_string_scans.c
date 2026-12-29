#include "q_string.h"

/* Q_strncmp remains a call in the original animation script parser. Keep
 * its candidate optimization boundary separate from the other string routines. */
enum {
    Q_STRING_COMPARE_LESS = -1,
    Q_STRING_COMPARE_EQUAL = 0,
    Q_STRING_COMPARE_GREATER = 1
};

int32_t Q_strncmp(const char *left, const char *right, int32_t count)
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
            return leftCharacter < rightCharacter ? Q_STRING_COMPARE_LESS : Q_STRING_COMPARE_GREATER;
        }
    } while (leftCharacter != '\0');
    return Q_STRING_COMPARE_EQUAL;
}

