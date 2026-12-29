#ifndef Q_SHARED_ENGINE_C_DECLS
#define Q_SHARED_ENGINE_C_DECLS
/*
 * Shared Quake helpers the engine links but the shared q_string.c, info.c and
 * math files do not yet define. Placement is provisional: keeping them in an
 * engine-only unit leaves the matched game and cgame images unchanged until
 * each shared file's per-module membership is established. Bodies are the
 * period Quake 3 forms; binary comparison has not been done.
 */
#include "qcommon/qcommon_limits.h"
#include "qcommon/q_string.h"
#include "math/q_math.h"

#include <string.h>

void Com_Printf(const char *format, ...);

#define INFO_PRINT_FIELD_WIDTH 20
#define INFO_PRINT_BUFFER_SIZE 512
#endif /* Q_SHARED_ENGINE_C_DECLS */

#if !defined(Q_SHARED_ENGINE_C_PIECE) || Q_SHARED_ENGINE_C_PIECE == 1
float Q_rsqrt(float number)
{
    long i;
    float x2, y;
    const float threehalfs = 1.5F;

    x2 = number * 0.5F;
    y = number;
    i = *(long *)&y;
    i = 0x5f3759df - (i >> 1);
    y = *(float *)&i;
    y = y * (threehalfs - (x2 * y * y));

    return y;
}
#endif

#if !defined(Q_SHARED_ENGINE_C_PIECE) || Q_SHARED_ENGINE_C_PIECE == 2
float AngleNormalize180(float angle)
{
    /* CoDUOMP.exe 0x00433d00 compares and subtracts binary32 constants. */
    angle = AngleNormalize360(angle);
    if (angle > 180.0f) {
        angle -= 360.0f;
    }
    return angle;
}
#endif

#if !defined(Q_SHARED_ENGINE_C_PIECE) || Q_SHARED_ENGINE_C_PIECE == 3
/* Source: CoDUOMP.exe 0x0043a5c0..0x0043a6c4. */
void Info_Print(const char *s)
{
    char key[INFO_PRINT_BUFFER_SIZE];
    char value[INFO_PRINT_BUFFER_SIZE];
    char *o;
    int l;

    if (*s == '\\')
        s++;
    while (*s) {
        o = key;
        while (*s && *s != '\\')
            *o++ = *s++;

        l = o - key;
        if (l < INFO_PRINT_FIELD_WIDTH) {
            memset(o, ' ', INFO_PRINT_FIELD_WIDTH - l);
            key[INFO_PRINT_FIELD_WIDTH] = 0;
        } else {
            *o = 0;
        }
        Com_Printf("%s", key);

        if (!*s) {
            Com_Printf("MISSING VALUE\n");
            return;
        }

        o = value;
        s++;
        while (*s && *s != '\\')
            *o++ = *s++;
        *o = 0;

        if (*s)
            s++;
        Com_Printf("%s\n", value);
    }
}
#endif

#if !defined(Q_SHARED_ENGINE_C_PIECE) || Q_SHARED_ENGINE_C_PIECE == 4
int32_t Q_strncmp(const char *left, const char *right, int32_t count)
{
    int c1, c2;

    do {
        c1 = *left++;
        c2 = *right++;

        if (!count--) {
            return 0;
        }

        if (c1 != c2) {
            return c1 < c2 ? -1 : 1;
        }
    } while (c1);

    return 0;
}
#endif
