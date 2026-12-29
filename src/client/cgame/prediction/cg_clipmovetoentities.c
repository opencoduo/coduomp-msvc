// Source: uo_cgame_mp_x86.dll 0x300350d0..0x3003530e
//
// CG_ClipMoveToEntities - refine a movement trace against the per-frame
// cg_solidEntities list. Inline brush models use CG_CM_INLINE_MODEL; encoded box
// and capsule solids use temporary collision models. The transformed collision
// trace is folded into the caller's running-best trace_t.
// The replacement name is confirmed by
// the same-module symbol-bearing Mac binary.
//
// ABI: plain RET at 0x3003530d (caller-cleaned cdecl); EIGHT 32-bit stack params,
// all read at fixed [ESP+disp] offsets proven by an ESP trace of the body. The
// first four (arg1..arg4) are forwarded verbatim into the per-entity trace trap;
// arg5 is the exclude id, arg6 a contents mask, arg7 selects the trace variant,
// and arg8/out is the caller's result buffer that this function refines in place.
//
// The canonical centity layout and collision-model syscall ids live in client_recovered.h.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "math/vector_macros.h"

void CG_ClipMoveToEntities(const vec3_t start, const vec3_t mins,
                          const vec3_t maxs, const vec3_t end,
                          int32_t skipNumber, int32_t mask,
                          int32_t capsule, trace_t *tr)
{
    int32_t i;
    int32_t x;
    int32_t zd;
    int32_t zu;
    int32_t contents;
    int32_t cmodel;
    vec3_t angles;
    vec3_t origin;
    vec3_t bmaxs;
    vec3_t bmins;
    trace_t trace;
    centity_t *cent;

    for (i = 0; i < cg_numSolidEntities; i++) {
        cent = cg_solidEntities[i];

        /* A vehicle temporarily removed from predicted-player collision. */
        if (cent->predictionCollisionActive) {
            continue;
        }
        if (cent->currentState.number == skipNumber) {
            continue;
        }

        if (cent->currentState.solid == SOLID_BMODEL) {
            cmodel = trap_CM_InlineModel(cent->currentState.itemIndex);
            BG_EvaluateTrajectory(&cent->currentState.apos, cg.physicsTime, angles);
            BG_EvaluateTrajectory(&cent->currentState.pos, cg.physicsTime, origin);
        } else {
            /* Encoded bounding box: half-width, height below and above the origin. */
            x = cent->currentState.solid & 255;
            zd = ((cent->currentState.solid >> 8) & 255) - 1;
            zu = ((cent->currentState.solid >> 16) & 255) - 32;

            bmins[0] = bmins[1] = -(float)x;
            bmaxs[0] = bmaxs[1] = (float)x;
            bmins[2] = -(float)zd;
            bmaxs[2] = (float)zu;

            switch (cent->currentState.eType) {
            case ET_PLAYER:
                contents = CONTENTS_BODY;
                break;
            default:
                contents = CONTENTS_SOLID;
                break;
            }
            if (!(mask & contents)) {
                continue;
            }

            if (cent->currentState.eFlags & EF_CAPSULE) {
                cmodel = (int32_t)trap_CM_TempCapsuleModel(bmins, bmaxs, contents);
            } else {
                cmodel = (int32_t)trap_CM_TempBoxModel(bmins, bmaxs, contents);
            }

            VectorSet(angles, 0.0f, 0.0f, 0.0f);
            VectorCopy(cent->lerpOrigin, origin);
        }

        if (capsule) {
            trap_CM_TransformedCapsuleTrace(&trace, start, end, mins, maxs, cmodel, mask, origin, angles);
        } else {
            trap_CM_TransformedBoxTrace(&trace, start, end, mins, maxs, cmodel, mask, origin, angles);
        }

        /* Keep the nearest hit; an all-solid trace always replaces the result. */
        if (trace.allsolid || trace.fraction < tr->fraction) {
            trace.entityNum = (uint16_t)cent->currentState.number;
            *tr = trace;
        } else if (trace.startsolid) {
            tr->startsolid = 1;
        }

        if (tr->allsolid) {
            return;
        }
    }
}
