/* BG_CheckProneTurned: the retail unit piece split from bg_prone_movement.c; bg_prone_movement.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_pmove.h"

#include "bg_player_state.h"
#include "math/q_math.h"

#include <math.h>
#include <stddef.h>

#pragma intrinsic(fabs)

#define PRONE_BODY_HEIGHT 30.0f
#define PRONE_BODY_LENGTH 60.0f
#define PRONE_TURN_LENGTH 45.0f
#define PRONE_TURN_BLEND_ANGLE 240.0f
#define PRONE_PITCH_RATE 70.0f
#define PRONE_GROUND_NORMAL_MIN_Z 0.7f

int32_t BG_CheckProneTurned(playerState_t *ps, float yaw,
                            pm_trace_fn_t traceFunc)
{
    float delta;
    float checkYaw;
    float fraction;
    float proneLength;

    delta = AngleDelta(yaw, ps->viewAngles[1]);
    fraction = (float)fabs((double)delta) / PRONE_TURN_BLEND_ANGLE;
    checkYaw = AngleNormalize360Accurate(yaw - (1.0f - fraction) * delta);
    proneLength = (1.0f - fraction) * PRONE_BODY_LENGTH + fraction * PRONE_TURN_LENGTH;

    return BG_CheckProne(
        ps->psClientNum, ps->psOrigin, ps->playerMaxs[0], PRONE_BODY_HEIGHT,
        checkYaw, &ps->torsoHeight, &ps->torsoPitch, &ps->waistPitch,
        qtrue, ps->groundEntityNum != ENTITYNUM_NONE, NULL, traceFunc,
        NULL, qfalse, proneLength, NULL);
}
