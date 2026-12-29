/* CG_GetTeamColor: retail cgame cg_newdraw (split from cgame_callbacks.c). */

#include <stdint.h>
#include <stddef.h>

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "reference_static_assert.h"

#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)

void CG_GetTeamColor(vec4_t color) /* 0x30032890 */
{
    int clientNum;

    clientNum = cg.snap->ps.psClientNum;
    if (bgs.clientinfo[clientNum].infoValid) {
        if (bgs.clientinfo[clientNum].team == TEAM_AXIS) {
            color[0] = 1.0f;
            color[1] = 0.0f;
            color[2] = 0.0f;
            color[3] = 0.25f;
            return;
        }
        if (bgs.clientinfo[clientNum].team == TEAM_ALLIES) {
            color[0] = color[1] = 0.0f;
            color[2] = 1.0f;
            color[3] = 0.25f;
            return;
        }
    }
    color[0] = 0.0f;
    color[1] = 0.17f;
    color[2] = 0.0f;
    color[3] = 0.25f;
}
