#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "math/vector_macros.h"

/*
 * CG_ScanForCrosshairEntity (0x3001a4d0) — Q3 cg_draw.c shape (same-module Mac
 * symbol): traces 8192 units along the view axis and latches the client under
 * the crosshair with the current time. A hit on a vehicle (contents test
 * 0x211) selects its occupant (currentState.vehicleEntityNum); the local
 * player and non-client entities are ignored.
 */

#define CG_CROSSHAIR_TRACE_DIST 8192.0f
/* Trace mask and the hittable-contents subset retested on the result; the
 * exact CONTENTS_* decomposition is unconfirmed. */
#define CG_CROSSHAIR_TRACE_MASK 0x2000211
#define CG_CROSSHAIR_HITTABLE_CONTENTS 0x211

void CG_ScanForCrosshairEntity(void)
{
    trace_t trace;
    vec3_t start, end;
    int entityNum;

    VectorCopy(cg.refdef.vieworg, start);
    end[0] = start[0] + cg.refdef.viewaxis[0][0] * CG_CROSSHAIR_TRACE_DIST;
    end[1] = start[1] + cg.refdef.viewaxis[0][1] * CG_CROSSHAIR_TRACE_DIST;
    end[2] = start[2] + cg.refdef.viewaxis[0][2] * CG_CROSSHAIR_TRACE_DIST;

    CG_Trace(&trace, start, vec3_origin, vec3_origin, end, cg.snap->ps.psClientNum, CG_CROSSHAIR_TRACE_MASK);
    entityNum = trace.entityNum;
    if ((trace.contents & CG_CROSSHAIR_HITTABLE_CONTENTS) && cg_entities[entityNum].currentState.eType == ET_VEHICLE) {
        entityNum = cg_entities[entityNum].currentState.vehicleEntityNum;
    }
    if (entityNum == cg.snap->ps.psClientNum) {
        return;
    }
    if (entityNum >= MAX_CLIENTS) {
        return;
    }
    cg.crosshairClientNum = entityNum;
    cg.crosshairClientTime = cg.time;
}
