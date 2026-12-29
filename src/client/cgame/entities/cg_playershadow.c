// Source: uo_cgame_mp_x86.dll 0x30032c20..0x30032d99
//
// CG_PlayerShadow (0x30032c20) — Q3 cg_players.c shape (LTCG ABI: shadowPlane in
// EAX, cent in ESI, qboolean in EAX). Traces 64 units down from the entity origin;
// with cg_shadows == 1 and the entity alive, projects a temporary markShadow decal
// faded by 1 - fraction and by the distance to the local player: none within 250
// (still returning qtrue), a ramp up to 512, a ramp down to 1024, culled beyond.
// The ramps use double literals; alpha and dist are float locals.

#include "client/cgame/client_recovered.h"
#include "math/vector_macros.h"

qboolean CG_PlayerShadow(float *shadowPlane, centity_t *cent)
{
    vec3_t end;
    trace_t trace;
    float alpha;
    float dist;
    float fade;

    *shadowPlane = 0;

    if (cg_shadows.integer == 0)
        return qfalse;

    VectorCopy(cent->lerpOrigin, end);
    end[2] -= 64.0f;

    trap_CM_BoxTrace(&trace, cent->lerpOrigin, end, 0, 0, 0, 0x2810011);

    if (trace.fraction == 1.0 || trace.fraction == 0)
        return qfalse;

    *shadowPlane = trace.endpos[2] + 1;

    if (cg_shadows.integer != 1)
        return qtrue;

    if (cent->currentState.eFlags & EF_DEAD)
        return qfalse;

    alpha = 1.0 - trace.fraction;

    dist = VectorDistance(cent->lerpOrigin, cg.snap->ps.psOrigin);
    if (dist > 250.0) {
        if (dist < 512.0)
            fade = (dist - 250.0) * 0.0038167938931297709;
        else if (dist > 1024.0)
            return qfalse;
        else
            fade = 1.0 - (dist - 512.0) * 0.001953125;
        alpha *= fade;

        CG_ImpactMark(cgs.media.shadowMarkShader, trace.endpos, trace.normal, 0, alpha, alpha, alpha, 1, qfalse, 16,
                      qtrue, -1);
    }

    return qtrue;
}
