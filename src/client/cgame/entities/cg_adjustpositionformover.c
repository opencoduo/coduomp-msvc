// Source: uo_cgame_mp_x86.dll 0x3001f5c0..0x3001f6ef
//
// CG_AdjustPositionForMover - compensate a world point for the motion of a mover
// entity between two client times.
//
// Given a point `in`, a mover entity number, and a from/to time pair, this
// evaluates the mover's position trajectory (currentState.pos, cent+0x0c) at both
// times, adds (posAt(toTime) - posAt(fromTime)) to `in`, and writes the result to
// `out`. It also evaluates the angle trajectory (currentState.apos, cent+0x30)
// delta into the optional `angleDelta` vec3 (skipped when NULL).
//
// The mover is only compensated when its currentState.eType is ET_MOVER(5) or
// ET_SCRIPTMOVER(8) (the [cent+0x4] == 5 || == 8 gate at 0x3001f5f6..0x3001f601 --
// note this reads the eType field at cent+0x4, NOT the pos trajectory type). For
// any other eType, or a moverNum outside [1, MAX_GENTITIES-2], `out` is a plain
// copy of `in`.
//
// REJECTED: the body is pure vec3 trajectory-delta math -- four BG_EvaluateTrajectory
// calls (callee 0x30005f30, identified by its own "BG_EvaluateTrajectory: unknown
// trType" diagnostic) plus component-wise FSUB/FADD -- with no string, key, or
// localization handling whatsoever.
//
// Register/stack ABI (proven by callers 0x30021e73 / 0x30035b3c / 0x30036014):
//   EAX = moverNum          (index into cg_entities[], stride 0x288)
//   EDI = in                (const source point)
//   ESI = out               (destination point)
//   [esp+4] = fromTime, [esp+8] = toTime, [esp+0xc] = angleDelta  (cdecl; RET,
//   caller `add esp,0xc`). The function reserves a 0x34-byte frame and additionally
//   pushes EBX/EBP only inside the mover branch (i386 register-save detail).
//
// Machine-code facts preserved:
//   - angleDelta (arg3) is zeroed on entry (0x3001f5cd..0x3001f5d3) whenever
//     non-NULL, BEFORE the range/type checks -- so on the copy paths it stays zero.
//   - moverNum guard: `moverNum > 0 && moverNum < 0x3fe` (signed JLE/JGE at
//     0x3001f5d7/0x3001f5e2). 0x3fe == MAX_GENTITIES - 2.
//   - The two trajectories handed to BG_EvaluateTrajectory are &cent->currentState.pos (EBP =
//     &cent + 0x0c, 0x3001f619) and &cent->currentState.apos (EBX = &cent + 0x30, 0x3001f633).
//   - out = (posAt(toTime) - posAt(fromTime)) + in   (FSUB then FADD [EDI],
//     0x3001f663..0x3001f6be). The pos deltas use toTime for two evals and
//     fromTime for the other two; per the stack-slot dataflow the SUBTRAHEND is the
//     fromTime evaluation, so the delta is toPos - fromPos.
//   - angleDelta = aposAt(toTime) - aposAt(fromTime), stored only when non-NULL
//     (TEST EAX,EAX / JZ at 0x3001f66f/0x3001f6c1).

#include <stddef.h>
#include <string.h>
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "math/vector_macros.h"

void CG_AdjustPositionForMover(const vec3_t in /* EDI */, int32_t moverNum /* EAX */,
                               int32_t fromTime, int32_t toTime, vec3_t out /* ESI */,
                               vec3_t angleDelta)
{
    centity_t *cent;
    vec3_t oldOrigin, origin, deltaOrigin;
    vec3_t oldAngles, angles, deltaAngles;

    if (angleDelta) {
        angleDelta[0] = angleDelta[1] = angleDelta[2] = 0;
    }

    if (moverNum <= 0 || moverNum >= ENTITYNUM_WORLD) {
        VectorCopy(in, out);
        return;
    }

    cent = &cg_entities[moverNum];
    if (cent->currentState.eType != ET_MOVER && cent->currentState.eType != ET_SCRIPTMOVER) {
        VectorCopy(in, out);
        return;
    }

    BG_EvaluateTrajectory(&cent->currentState.pos, fromTime, oldOrigin);
    BG_EvaluateTrajectory(&cent->currentState.apos, fromTime, oldAngles);

    BG_EvaluateTrajectory(&cent->currentState.pos, toTime, origin);
    BG_EvaluateTrajectory(&cent->currentState.apos, toTime, angles);

    deltaOrigin[0] = origin[0] - oldOrigin[0];
    deltaOrigin[1] = origin[1] - oldOrigin[1];
    deltaOrigin[2] = origin[2] - oldOrigin[2];
    deltaAngles[0] = angles[0] - oldAngles[0];
    deltaAngles[1] = angles[1] - oldAngles[1];
    deltaAngles[2] = angles[2] - oldAngles[2];

    out[0] = in[0] + deltaOrigin[0];
    out[1] = in[1] + deltaOrigin[1];
    out[2] = in[2] + deltaOrigin[2];

    if (angleDelta) {
        VectorCopy(deltaAngles, angleDelta);
    }
}
