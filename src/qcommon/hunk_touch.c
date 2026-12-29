#include "hunk.h"

#include <stdint.h>

enum {
    HUNK_TOUCH_WORD_SHIFT = 2,
    HUNK_TOUCH_WORD_STRIDE = 64
};

int Sys_Milliseconds(void);
void Com_Printf(const char *format, ...);

/*
 * CoDUOMP.exe 0x004356a0 and coduo_lnxded 0x0806bcbf retain the same two
 * pretouch loops and final diagnostic.  Retail uses signed int indices
 * (SAR/JL, 0x004356da..0x0043570e).
 */
void Com_TouchMemory(void)
{
    int start, end;
    int i, j;
    int sum;

    start = Sys_Milliseconds();

    sum = 0;

    j = hunk_low.permanent >> HUNK_TOUCH_WORD_SHIFT;
    for (i = 0; i < j; i += HUNK_TOUCH_WORD_STRIDE) {
        sum += ((int *)hunk_data)[i];
    }

    i = (s_hunkTotal - hunk_high.permanent) >> HUNK_TOUCH_WORD_SHIFT;
    j = hunk_high.permanent >> HUNK_TOUCH_WORD_SHIFT;
    for (; i < j; i += HUNK_TOUCH_WORD_STRIDE) {
        sum += ((int *)hunk_data)[i];
    }

    end = Sys_Milliseconds();

    Com_Printf("Com_TouchMemory: %i msec. Using sum: %d\n", end - start, sum);
}
