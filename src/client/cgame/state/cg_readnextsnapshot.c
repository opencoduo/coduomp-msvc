// Source: uo_cgame_mp_x86.dll 0x3003d220..0x3003d2cb
//
// CG_ReadNextSnapshot — read the next available engine snapshot into the free one
// of the two double-buffered cg_activeSnapshots slots and return it, or NULL when
// no newer snapshot is (yet) available.
//
// Its caller
// CG_ProcessSnapshots (0x3003d2d0) references the sibling string
// "CG_ProcessSnapshots: n < cg.latestSnapshotNum".
//
// The two data buffers 0x30459168 / 0x3046e188 (mechanically owner=keywordhash_key)
// are the cg.activeSnapshots[2] double buffer; 0x30447ab4 (owner=g_runframe) is
// cg.processedSnapshotNum; 0x30459158 is cg.latestSnapshotNum; the ring at
// 0x305380a4/0x305382a4/0x305384a4 (owner=vector4scale) is the lagometer snapshot
// ring lagometer. All resolved by machine-code producer/consumer evidence and
// renamed at their globals.h/globals.c definitions.
//
// ABI: standard cdecl, caller-cleaned. ESI is callee-saved (PUSH ESI / POP ESI);
// modelled as ordinary source-level control flow. Signed compares (JLE/JGE/JL) on
// processedSnapshotNum / latestSnapshotNum are preserved as signed int math.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

snapshot_t *CG_ReadNextSnapshot(void)
{
    qboolean r;
    snapshot_t *dest;

    if (cg.latestSnapshotNum > cgs.processedSnapshotNum + 1000) {
        CG_Printf("WARNING: CG_ReadNextSnapshot: way out of range, %i > %i\n",
                         cg.latestSnapshotNum, cgs.processedSnapshotNum);
    }

    while (cgs.processedSnapshotNum < cg.latestSnapshotNum) {
        /* Decide which of the two slots to load it into. */
        if (cg.snap == &cg.activeSnapshots[0]) {
            dest = &cg.activeSnapshots[1];
        } else {
            dest = &cg.activeSnapshots[0];
        }

        /* Try to read the snapshot from the client system. */
        cgs.processedSnapshotNum++;
        r = trap_GetSnapshot(cgs.processedSnapshotNum, dest);

        /* If it succeeded, return. */
        if (r) {
            CG_AddLagometerSnapshotInfo(dest);
            return dest;
        }

        /* A dropped snapshot: record it and try any later ones. */
        CG_AddLagometerSnapshotInfo(NULL);
    }

    /* Nothing left to read. */
    return NULL;
}
