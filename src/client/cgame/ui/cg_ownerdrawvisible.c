/* CG_OwnerDrawVisible: retail cgame cg_newdraw (split from cgame_callbacks.c). */

#include <stdint.h>
#include <stddef.h>

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "reference_static_assert.h"

#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)

qboolean CG_OwnerDrawVisible(int flags) /* 0x300318d0 */
{
    enum {
        CG_SHOW_HEALTHCRITICAL = 0x80,
        CG_SHOW_SINGLEPLAYER = 0x100,
        CG_SHOW_HEALTHOK = 0x4000,
        CG_SHOW_TEAMINFO = 0x8000,
        CG_SHOW_NOTEAMINFO = 0x10000,
        CG_HEALTH_CRITICAL_LEVEL = 25
    };

    if (flags & CG_SHOW_TEAMINFO) {
        return (cg_currentSelectedPlayer.integer == cg_hudEmitCount);
    }
    if (flags & CG_SHOW_NOTEAMINFO) {
        return !(cg_currentSelectedPlayer.integer == cg_hudEmitCount);
    }
    if (flags & CG_SHOW_HEALTHCRITICAL) {
        if (cg.snap->ps.stats[STAT_HEALTH] < CG_HEALTH_CRITICAL_LEVEL) {
            return qtrue;
        }
    }
    if (flags & CG_SHOW_HEALTHOK) {
        if (cg.snap->ps.stats[STAT_HEALTH] > CG_HEALTH_CRITICAL_LEVEL) {
            return qtrue;
        }
    }
    /* 0x30031929: retail keeps the first copy of the merged `return qtrue`
     * (HEALTHOK jumps back with JG), which needs a later flag test whose arm
     * also returns qfalse; the compiler merges it with the final return, so
     * its flag is unrecoverable. Q3 TA's next test (CG_SHOW_SINGLEPLAYER)
     * stands in; CoD has no single-player gametype to report. */
    if (flags & CG_SHOW_SINGLEPLAYER) {
        return qfalse;
    }
    return qfalse;
}
