// Source: uo_cgame_mp_x86.dll 0x3003c9d0..0x3003ca22

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_SetInitialSnapshot (0x3003c9d0; Mac traceback name, Q3 role): install
 * the first snapshot of a server session as cg.snap, restart the client
 * clocks from its server time, invalidate every entity, restore the sound
 * volume, and tail-call the next transition stage (0x30034d40).
 * CG_ProcessSnapshots calls it for the first snapshot and after a server
 * restart (Mac calls both sites); LTCG inlines the first and passes snap in
 * EAX at the second (0x3003d3e6).
 */
void CG_SetInitialSnapshot(snapshot_t *snap)
{
    int serverTime;
    int i;

    cg.snap = snap;
    serverTime = snap->serverTime;
    cg.time = serverTime;
    bg.time = serverTime;
    cg.oldTime = serverTime;

    for (i = 0; i < MAX_GENTITIES; i++) {
        cg_entities[i].currentValid = qfalse;
    }

    trap_MSS_FadeAllSounds(1.0f, 0);

    CG_Respawn();
}
