// Source: uo_cgame_mp_x86.dll 0x300173c0..0x300174b0
//
// CG_Fade_f -- console-command setter for the timed screen/FOV fade animator.
// The same-module Mac symbol has the same command role. Windows requires six
// argv entries, parses the first three color components (their results are not
// retained by this build), uses argv[4] as alpha/255 and argv[5] as seconds.

#include "client/cgame/client_recovered.h"

#include <stdlib.h>

#define CG_FADE_MIN_ARGC 6
#define CG_MILLISECONDS_PER_SECOND 1000

/* RTCW CG_Fade (0x3001ab50, cg_startfovfade.c), inlined here as in RTCW
 * CG_Fade_f. */
void CG_Fade(int r, int g, int b, int a, int time, int duration);

void CG_Fade_f(void)
{
    int r;
    int g;
    int b;
    int a;
    int duration;

    if (trap_Argc() < CG_FADE_MIN_ARGC) {
        return;
    }

    /* The color components are parsed; CG_Fade ignores them. */
    r = atoi(CG_Argv(1));
    g = atoi(CG_Argv(2));
    b = atoi(CG_Argv(3));
    a = atoi(CG_Argv(4));
    duration = atoi(CG_Argv(5)) * CG_MILLISECONDS_PER_SECOND;

    CG_Fade(r, g, b, a, cg.time, duration);
}
