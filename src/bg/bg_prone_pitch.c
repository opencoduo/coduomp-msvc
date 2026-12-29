/* PM_UpdatePronePitch: the retail unit piece split from bg_prone_movement.c; bg_prone_movement.c includes it in place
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

void PM_UpdatePronePitch(void)
{
    const float *groundNormal;
    float delta;
    float targetPitch;

    if ((pm->ps->playerStateFlags & PMF_PRONE) == 0) {
        return;
    }

    if (pm->ps->groundEntityNum == ENTITYNUM_NONE) {
        groundNormal = pml.groundPlane == 0
                           ? NULL
                           : pml.groundTrace.normal;
        if (BG_CheckProne(
                pm->ps->psClientNum, pm->ps->psOrigin,
                pm->ps->playerMaxs[0], PRONE_BODY_HEIGHT, pm->ps->proneDirection,
                &pm->ps->torsoHeight, &pm->ps->torsoPitch,
                &pm->ps->waistPitch, qtrue,
                pm->ps->groundEntityNum != ENTITYNUM_NONE,
                groundNormal, pm->trace3, pm->trace2, qfalse, PRONE_BODY_LENGTH,
                pm->entityType) == 0 ||
            pm->waterlevel != 0) {
            BG_AddPredictableEventToPlayerstate(
                EV_STANCE_FORCE_CROUCH, 0, pm->ps);
            pm->ps->playerStateFlags |= PMF_PRONE_BLOCKED;
        }
    } else if (pml.groundPlane != 0 &&
               pml.groundTrace.normal[2] < PRONE_GROUND_NORMAL_MIN_Z) {
        BG_AddPredictableEventToPlayerstate(
            EV_STANCE_FORCE_CROUCH, 0, pm->ps);
    }

    if (pml.groundPlane != 0) {
        targetPitch = PitchForYawOnNormal(pm->ps->proneDirection, pml.groundTrace.normal);
    } else {
        targetPitch = 0.0f;
    }
    {
        delta = AngleDelta(targetPitch, pm->ps->proneDirectionPitch);

        if (delta != 0.0f) {
            if (PM_FloatAbs(delta) > pml.frametime * PRONE_PITCH_RATE) {
                pm->ps->proneDirectionPitch += PM_FloatSign(delta) * (pml.frametime * PRONE_PITCH_RATE);
            } else {
                pm->ps->proneDirectionPitch += delta;
            }
            pm->ps->proneDirectionPitch = AngleNormalize180Accurate(
                pm->ps->proneDirectionPitch);
        }
    }

    if (pml.groundPlane != 0) {
        targetPitch = PitchForYawOnNormal(pm->ps->viewAngles[1], pml.groundTrace.normal);
    } else {
        targetPitch = 0.0f;
    }
    {
        delta = AngleDelta(targetPitch, pm->ps->proneTorsoPitch);

        if (delta != 0.0f) {
            if (PM_FloatAbs(delta) > pml.frametime * PRONE_PITCH_RATE) {
                pm->ps->proneTorsoPitch += PM_FloatSign(delta) * (pml.frametime * PRONE_PITCH_RATE);
            } else {
                pm->ps->proneTorsoPitch += delta;
            }
            pm->ps->proneTorsoPitch = AngleNormalize180Accurate(
                pm->ps->proneTorsoPitch);
        }
    }
}
