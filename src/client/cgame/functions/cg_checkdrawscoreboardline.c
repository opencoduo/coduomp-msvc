/* CG_CheckDrawScoreboardLine: retail cgame cg_scoreboard (split from recovered_medium_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>
#include <string.h>

qboolean CG_CheckDrawScoreboardLine(int32_t *line, float y,
                                     float height) /* 0x30036ed0 */
{
    if (cg.scoreboardOverflowed) {
        return qfalse;
    }
    if (*line < cg.scoreboardScrollPos) {
        (*line)++;
        return qfalse;
    }
    if (y + height > 432) {
        cg.scoreboardOverflowed = qtrue;
        return qfalse;
    }
    (*line)++;
    return qtrue;
}
