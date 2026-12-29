// Source: uo_cgame_mp_x86.dll 0x3003d2d0..0x3003d46b
//
// CG_ProcessSnapshots (0x3003d2d0) — the Q3 per-frame snapshot pump, named by
// its two error strings. As in Q3 it installs the first active snapshot, then
// steps cg.snap/cg.nextSnap until cg.time lies in their window. The UO loop
// reinstalls on a SNAPFLAG_SERVERCOUNT toggle. The Mac body calls
// CG_SetInitialSnapshot at both install sites; retail inlines the first
// (0x3003d33c) and calls the second (0x3003d3e8). The Q3 loop statements
// (`while (!cg.snap)`, `do { ... } while (1)`) give LTCG that inlining split;
// an if + do-while first loop and a for (;;) second loop inline neither.

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

/* 0x3003c9d0, cg_installsnapshotreseteffects.c. */
void CG_SetInitialSnapshot(snapshot_t *snap);

void CG_ProcessSnapshots(void)
{
    snapshot_t *snap;
    int n;

    trap_GetCurrentSnapshotNumber(&n, &cg.latestSnapshotTime);
    if (n != cg.latestSnapshotNum) {
        if (n < cg.latestSnapshotNum) {
            CG_Error("CG_ProcessSnapshots: n < cg.latestSnapshotNum");
        }
        cg.latestSnapshotNum = n;
    }
    bg.levelFrameTime = cg.latestSnapshotTime;

    while (!cg.snap) {
        snap = CG_ReadNextSnapshot();
        if (!snap) {
            return;
        }
        if (!(snap->snapFlags & SNAPFLAG_NOT_ACTIVE)) {
            CG_SetInitialSnapshot(snap);
            CG_SetNextSnap(snap);
            CG_TransitionSnapshot();
        }
    }

    CG_SetFrameInterpolation();

    do {
        if (cg.nextSnap == cg.snap) {
            snap = CG_ReadNextSnapshot();
            if (!snap) {
                break;
            }
            if ((snap->snapFlags ^ cg.snap->snapFlags) & SNAPFLAG_SERVERCOUNT) {
                CG_SetInitialSnapshot(snap);
                CG_SetNextSnap(snap);
                CG_TransitionSnapshot();
                continue;
            }
            if (snap->serverTime - cg.snap->serverTime < 0) {
                CG_Error("CG_ProcessSnapshots: Server time went backwards");
            }
            CG_SetNextSnap(snap);
        }
        if (cg.time - cg.snap->serverTime >= 0 && cg.time - cg.nextSnap->serverTime < 0) {
            break;
        }
        CG_TransitionSnapshot();
    } while (1);

    {
        int serverTime = cg.snap->serverTime;

        if (cg.time - serverTime < 0) {
            cg.time = serverTime;
            bg.time = serverTime;
        }
    }
}
