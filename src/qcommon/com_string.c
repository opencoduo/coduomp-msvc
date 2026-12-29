#include "com_string.h"

#include <stdint.h>

/*
 * The Windows client and Linux dedicated-server bodies implement the same
 * bounded append operation:
 *
 *   CoDUOMP.exe   0x0043d7e0
 *   coduo_lnxded  0x08072dde
 *
 * The same-module Mac client exports the canonical name Com_AddToString.  The
 * signed byte comparison is intentional: an empty argument or any argument
 * containing a byte whose signed value is at most ASCII space is quoted.
 */
int32_t Com_AddToString(const char *add, char *msg, int32_t len,
                        int32_t maxlen, qboolean mayAddQuotes)
{
    qboolean hasSpaces;
    int32_t i;

    /* 0x0043d813: the opening quote is written inside the quoting test, so
     * the unquoted path goes straight to the copy loop. */
    hasSpaces = qfalse;
    if (mayAddQuotes) {
        if (*add) {
            for (i = 0; i < maxlen - len; i++) {
                if (!add[i])
                    break;
                if (add[i] <= ' ') {
                    hasSpaces = qtrue;
                    break;
                }
            }
        } else {
            hasSpaces = qtrue;
        }
        if (hasSpaces && len < maxlen)
            msg[len++] = '"';
    }

    for (i = 0; len < maxlen && add[i]; i++)
        msg[len++] = add[i];

    if (hasSpaces && len < maxlen)
        msg[len++] = '"';

    return len;
}
