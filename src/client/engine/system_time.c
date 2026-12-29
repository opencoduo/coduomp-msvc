
#include "q_shared.h"

#include <limits.h>
#include <math.h>

#include <windows.h>
#include <mmsystem.h>

int sys_timeBase; /* Quake 3 win_shared.c name; original 0x0489bc3c, the win_shared unit's only common object */

enum {
    SYS_DATE_BUFFER_BYTES = 10,
    SYS_TIME_BUFFER_BYTES = 7,
    SYS_TIME_BUFFER_OFFSET = 9
};

/* Source: CoDUOMP.exe 0x0046dff0..0x0046e01b.
 * Name: exact same-module Mac symbol Sys_Milliseconds. */
int Sys_Milliseconds(void)
{
    int sys_curtime;
    /* Retail 0x0389fddc is an explicit-zero static of this unit (region 2), the Quake 3 local flag. */
    static qboolean initialized = qfalse;

    if (initialized == qfalse) {
        sys_timeBase = timeGetTime();
        initialized = qtrue;
    }

    /* Retail callers divide the result as a signed int (RB_Text_PaintWithCursor
     * cursor blink: cdq/and edx,0xff/add/sar 8 at 0x004c07a6 and 0x004c087f). */
    sys_curtime = timeGetTime() - sys_timeBase;
    return sys_curtime;
}

/* Source: CoDUOMP.exe 0x0046e020..0x0046e05b.
 * Name: exact same-module Mac symbol Sys_DateTimeStamp. The Windows calls
 * produce "yyyyMMdd-HHmmss" in one static sixteen-byte buffer; the second
 * call intentionally begins over the date call's terminating byte. */
char *Sys_DateTimeStamp(void)
{
    /* win_shared region 1, 0x009d0504..0x009d0513. The original name is unknown;
     * `s_timestamp` (after Quake 3's s_userName in the same unit) gives retail's c1 key order. */
    static char s_timestamp[16];

    (void)GetDateFormatA(
        LOCALE_SYSTEM_DEFAULT, 0, NULL, "yyyyMMdd-",
        s_timestamp, SYS_DATE_BUFFER_BYTES);
    (void)GetTimeFormatA(
        LOCALE_SYSTEM_DEFAULT, 0, NULL, "HHmmss",
        &s_timestamp[SYS_TIME_BUFFER_OFFSET],
        SYS_TIME_BUFFER_BYTES);
    return s_timestamp;
}

/* Source: CoDUOMP.exe 0x0046e060..0x0046e06f. There are no direct callers
 * and no Mac counterpart.
 * Name: Quake 3 win_shared.c fastftol, the same position before Sys_SnapVector: load one float, FISTP it
 * under the active rounding mode into its static `tmp` and return it. Masked x87 invalid conversions produce
 * INT32_MIN. `tmp` is win_shared region 1 (0x009d0500; key ?tmp@?1??fastftol@@9@9 sorts first, as retail). */
long fastftol(float f)
{
    static int tmp;

    __asm fld f
    __asm fistp tmp

    return tmp;
}

/* Source: CoDUOMP.exe 0x0046e070..0x0046e0b4.
 * Name: exact same-module Mac symbol Sys_SnapVector. Each input float is
 * rounded according to the active floating-point rounding mode (FISTP) and
 * stored back as an exactly integral float. */
void Sys_SnapVector(float *v)
{
    int32_t i;
    float f;

    f = *v;
    __asm fld f
    __asm fistp i
    *v = i;
    v++;
    f = *v;
    __asm fld f
    __asm fistp i
    *v = i;
    v++;
    f = *v;
    __asm fld f
    __asm fistp i
    *v = i;
}
