// Source: uo_cgame_mp_x86.dll 0x3003f610..0x3003f994
//
// CG_OffsetThirdPersonView — position the ordinary chase camera behind the
// predicted player, clip it against world geometry, and aim it back at a focus
// point 512 units in front of the player.  The role is proved by the view-origin
// and view-angle dataflow and by its call from the third-person branch of the
// refdef builder at 0x30041cb1.  The size-only Scr_Vehicle_DamageScale guess is
// rejected; this function reads no vehicle damage state.
#include "../client_recovered.h"
#include "../globals.h"

#include <math.h>
#include <stdint.h>

#define CG_THIRD_PERSON_TRACE_MASK 0x31
#define CG_THIRD_PERSON_LIFT_TRACE_MASK 0x20
#define CG_THIRD_PERSON_FOCUS_DISTANCE 512.0f

void CG_OffsetThirdPersonView(void)
{
    vec3_t forward;
    vec3_t right;
    vec3_t up;
    vec3_t view;
    vec3_t focusAngles;
    trace_t trace;
    vec3_t focusPoint;
    float focusDist;
    float scale;

    cg.refdef.vieworg[2] += cg.predictedPlayerState.viewHeightCurrent;

    focusAngles[0] = cg.refdefViewAngles[0];
    focusAngles[1] = cg.refdefViewAngles[1];
    focusAngles[2] = cg.refdefViewAngles[2];

    if (cg.predictedPlayerState.pmType >= PM_TYPE_DEAD) {
        focusAngles[1] = cg.predictedPlayerState.stats[STAT_DEAD_YAW];
        cg.refdefViewAngles[1] = cg.predictedPlayerState.stats[STAT_DEAD_YAW];
    }

    if (focusAngles[0] > 45.0f) {
        focusAngles[0] = 45.0f;
    }
    AngleVectors(focusAngles, forward, NULL, NULL);

    focusPoint[0] = cg.refdef.vieworg[0] + CG_THIRD_PERSON_FOCUS_DISTANCE * forward[0];
    focusPoint[1] = cg.refdef.vieworg[1] + CG_THIRD_PERSON_FOCUS_DISTANCE * forward[1];
    focusPoint[2] = cg.refdef.vieworg[2] + CG_THIRD_PERSON_FOCUS_DISTANCE * forward[2];

    view[0] = cg.refdef.vieworg[0];
    view[1] = cg.refdef.vieworg[1];
    view[2] = cg.refdef.vieworg[2];

    view[2] += 8.0f;

    cg.refdefViewAngles[0] *= 0.5;
    cg.refdefViewAngles[1] -= cg_thirdPersonAngle.value;

    AngleVectors(cg.refdefViewAngles, forward, right, up);

    scale = -cg_thirdPersonRange.value;
    view[0] = view[0] + forward[0] * scale;
    view[1] = view[1] + forward[1] * scale;
    view[2] = view[2] + forward[2] * scale;

    CG_Trace(&trace, cg.refdef.vieworg, cg_thirdPersonTraceMins, cg_thirdPersonTraceMaxs, view, cg.predictedPlayerState.psClientNum, CG_THIRD_PERSON_TRACE_MASK);

    if (trace.fraction != 1.0) {
        view[0] = trace.endpos[0];
        view[1] = trace.endpos[1];
        view[2] = trace.endpos[2];
        view[2] += (1.0f - trace.fraction) * 32.0f;

        CG_Trace(&trace, cg.refdef.vieworg, cg_thirdPersonTraceMins, cg_thirdPersonTraceMaxs, view, cg.predictedPlayerState.psClientNum, CG_THIRD_PERSON_TRACE_MASK);
        view[0] = trace.endpos[0];
        view[1] = trace.endpos[1];
        view[2] = trace.endpos[2];

        if (trace.allsolid && (trace.contents & CG_THIRD_PERSON_LIFT_TRACE_MASK)) {
            vec3_t start;

            start[0] = view[0];
            start[1] = view[1];
/* The cast places the start[2] FSTP after the trace argument LEAs
 * (0x3003f8c6). */
            start[2] = (float)(view[2] + 1000.0f);
            CG_Trace(&trace, start, cg_thirdPersonTraceMins, cg_thirdPersonTraceMaxs, view, cg.predictedPlayerState.psClientNum, CG_THIRD_PERSON_LIFT_TRACE_MASK);
            view[0] = trace.endpos[0];
            view[1] = trace.endpos[1];
            view[2] = trace.endpos[2];
        }
    }

    cg.refdef.vieworg[0] = view[0];
    cg.refdef.vieworg[1] = view[1];
    cg.refdef.vieworg[2] = view[2];

    focusPoint[0] = focusPoint[0] - cg.refdef.vieworg[0];
    focusPoint[1] = focusPoint[1] - cg.refdef.vieworg[1];
    focusPoint[2] = focusPoint[2] - cg.refdef.vieworg[2];
    focusDist = sqrt(focusPoint[0] * focusPoint[0] + focusPoint[1] * focusPoint[1]);
    if (focusDist < 1.0f) {
        focusDist = 1.0f;
    }
    cg.refdefViewAngles[0] = (float)atan2(focusPoint[2], focusDist) * -57.295776f;
}
