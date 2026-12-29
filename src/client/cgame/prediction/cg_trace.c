// Source: uo_cgame_mp_x86.dll 0x30035310..0x3003538d

#include "client/cgame/client_recovered.h"

#include <stddef.h>
#include "reference_static_assert.h"

/* Layout guards for the trap-filled result: the two individually-accessed fields
 * (fraction at +0x00, entityNum at +0x28) and the 48-byte total the final REP MOVSD
 * (ECX=12 dwords) copies out. Proven at the i386 target width. */
REFERENCE_STATIC_ASSERT(cg_trace_11, offsetof(trace_t, fraction) == 0x00); /* "trace_t.fraction at +0x00" */
REFERENCE_STATIC_ASSERT(cg_trace_13, offsetof(trace_t, entityNum) == 0x28); /* "trace_t.entityNum at +0x28" */
REFERENCE_STATIC_ASSERT(cg_trace_15, sizeof(trace_t) == 0x30); /* "trace_t is 48 bytes (12 dwords copied by REP MOVSD)" */

/*
 * CG_Trace (0x30035310): box trace against the world (CG_CM_BOX_TRACE), stamp
 * entityNum by whether the trace reached the far end, clip against the solid
 * entity list with CG_ClipMoveToEntities, then copy the 48-byte result out.
 *
 * LTCG gives this function a custom convention: EAX = mask, ECX = end,
 * EBX = maxs, and stack dwords result, start, mins, skipNumber in declaration
 * order (plain RET, caller-cleaned). The declaration keeps the source parameter
 * order; the compiler selects the register parameters.
 *
 *   30035336..30035353  FLD t.fraction; FLD 1.0 (double); FUCOMPP; store 1022,
 *                       then 1023 only when equal (TEST AH,0x44; JP skips).
 *   3003536f            CG_ClipMoveToEntities(start, mins, maxs, end,
 *                       skipNumber, mask, 0, &t), all stack arguments.
 *   3003537b..30035384  REP MOVSD 12 dwords from t to *result.
 */
void CG_Trace(trace_t *result, const vec3_t start, const vec3_t mins,
              const vec3_t maxs, const vec3_t end, int32_t skipNumber,
              int32_t mask)
{
    trace_t t;

    /* Mac CG_Trace calls trap_CM_BoxTrace (Quake 3 form). Inlined, the wrapper's
     * parameter copies number CG_Vehicle_DoControllers' inlined copy. */
    trap_CM_BoxTrace(&t, start, end, mins, maxs, 0, mask);
    t.entityNum = t.fraction != 1.0 ? ENTITYNUM_WORLD : ENTITYNUM_NONE;

    CG_ClipMoveToEntities(start, mins, maxs, end, skipNumber, mask, 0, &t);

    *result = t;
}
