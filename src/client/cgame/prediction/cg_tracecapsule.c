// Source: uo_cgame_mp_x86.dll 0x30035390..0x30035417

#include "client/cgame/client_recovered.h"

#include <stddef.h>
#include "reference_static_assert.h"

/* Layout guards for the trap-filled result: the two individually-accessed fields
 * (fraction at +0x00, entityNum at +0x28) and the 48-byte total that the final REP
 * MOVSD (ECX=12 dwords) copies out. Proven at the i386 target width. */
REFERENCE_STATIC_ASSERT(cg_tracecapsule_11, offsetof(trace_t, fraction) == 0x00); /* "trace_t.fraction at +0x00" */
REFERENCE_STATIC_ASSERT(cg_tracecapsule_13, offsetof(trace_t, entityNum) == 0x28); /* "trace_t.entityNum at +0x28" */
REFERENCE_STATIC_ASSERT(cg_tracecapsule_15, sizeof(trace_t) == 0x30); /* "trace_t is 48 bytes (12 dwords copied by REP MOVSD)" */

/*
 * CG_TraceCapsule (0x30035390): capsule twin of CG_Trace. Its address is
 * published as a trace callback (0x30020865, 0x30035508, 0x3003585b,
 * 0x30035ac1), so all seven arguments use the standard cdecl stack layout.
 * Differences from CG_Trace: trap CG_CM_CAPSULE_TRACE (0x28) instead of
 * CG_CM_BOX_TRACE, and 1 instead of 0 in CG_ClipMoveToEntities' capsule slot.
 *
 *   300353bf..300353dc  FLD t.fraction; FLD 1.0 (double); FUCOMPP; store 1022,
 *                       then 1023 only when equal.
 *   300353f8            CG_ClipMoveToEntities(start, mins, maxs, end,
 *                       skipNumber, mask, 1, &t), all stack arguments.
 *   30035404..3003540d  REP MOVSD 12 dwords from t to *result.
 */
void CG_TraceCapsule(trace_t *result, const vec3_t start, const vec3_t mins,
                     const vec3_t maxs, const vec3_t end,
                     int32_t skipNumber, int32_t mask)
{
    trace_t t;

    /* Mac CG_TraceCapsule calls trap_CM_CapsuleTrace, as CG_Trace does. */
    trap_CM_CapsuleTrace(&t, start, end, mins, maxs, 0, mask);
    t.entityNum = t.fraction != 1.0 ? ENTITYNUM_WORLD : ENTITYNUM_NONE;

    /* This twin passes 1 (not 0) in the solid-entity helper's capsule slot. */
    CG_ClipMoveToEntities(start, mins, maxs, end, skipNumber, mask, 1, &t);

    *result = t;
}
