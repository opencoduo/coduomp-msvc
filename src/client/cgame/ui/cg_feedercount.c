/* CG_FeederCount: retail cgame cg_main (split from cgame_callbacks.c). */

#include <stdint.h>
#include <stddef.h>

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "reference_static_assert.h"

#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)

/* "clientInfo_t.team +0x2c" */

int CG_FeederCount(float feederID) /* 0x3002d480 */
{
    enum {
        FEEDER_AXIS_PLAYERS = 5,
        FEEDER_ALLIES_PLAYERS = 6,
        FEEDER_SCOREBOARD = 11
    };
    int i, count;

    count = 0;
    if (feederID == FEEDER_AXIS_PLAYERS) {
        for (i = 0; i < cg.numScores; i++) {
            if (cg.scores[i].team == TEAM_AXIS) {
                count++;
            }
        }
    } else if (feederID == FEEDER_ALLIES_PLAYERS) {
        for (i = 0; i < cg.numScores; i++) {
            if (cg.scores[i].team == TEAM_ALLIES) {
                count++;
            }
        }
    } else if (feederID == FEEDER_SCOREBOARD) {
        return cg.numScores;
    }
    return count;
}
