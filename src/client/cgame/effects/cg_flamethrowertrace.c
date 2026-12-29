// Source: uo_cgame_mp_x86.dll 0x30025cd0..0x30025d94

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <stddef.h>
#include <string.h>
#include "reference_static_assert.h"

/* Layout guards for the fields this function individually touches on the local
 * body-trace result and on the caller's world-trace result: fraction (+0x00),
 * entityNum (+0x28), allsolid (+0x2e), and the 48-byte total the final REP MOVSD
 * (ECX=12 dwords) copies out. Proven at the i386 target width. */
REFERENCE_STATIC_ASSERT(cg_flamethrowertrace_14, offsetof(trace_t, fraction) == 0x00); /* "trace_t.fraction at +0x00" */
REFERENCE_STATIC_ASSERT(cg_flamethrowertrace_16, offsetof(trace_t, entityNum) == 0x28); /* "trace_t.entityNum at +0x28" */
REFERENCE_STATIC_ASSERT(cg_flamethrowertrace_18, offsetof(trace_t, allsolid) == 0x2e); /* "trace_t.allsolid at +0x2e" */
REFERENCE_STATIC_ASSERT(cg_flamethrowertrace_20, sizeof(trace_t) == 0x30); /* "trace_t is 48 bytes (12 dwords copied by REP MOVSD)" */

/*
 * CG_FlamethrowerTrace (0x30025cd0). LTCG passes mask in EAX, maxs in ECX and
 * mins in EDX, and result/start/end/skipNumber on the stack in that order, as
 * at the CG_AddFlameChunks call 0x3002828c. With the retained trap wrappers
 * (0x3d7d0, 0x3d8a0) inlined, this parameter order yields that assignment and
 * keeps end in EBP. The world trace is refined against the local player's
 * capsule unless skipNumber is the local client; a body hit (allsolid) or a
 * nearer fraction replaces *result.
 */
void CG_FlamethrowerTrace(trace_t *result, const vec3_t start, const vec3_t mins, const vec3_t end, int32_t skipNumber, const vec3_t maxs, int32_t mask)
{
    trace_t t;
    int cmodel;

    CG_Trace(result, start, mins, maxs, end, skipNumber, mask);

    if (skipNumber == cg.snap->ps.psClientNum) {
        return;
    }

    cmodel = trap_CM_TempCapsuleModel(cg.snap->ps.playerMins, cg.snap->ps.playerMaxs, CONTENTS_BODY);
    trap_CM_TransformedCapsuleTrace(&t, start, end, mins, maxs, cmodel, mask, cg.snap->ps.psOrigin, vec3_origin);

    if (t.allsolid || t.fraction < result->fraction) {
        t.entityNum = cg.snap->ps.psClientNum;
        *result = t;
    }
}

