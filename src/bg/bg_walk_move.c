#include <math.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
#include "bg_pmove.h"

#include "math/q_math.h"

#include <math.h>
#include <stdint.h>

#define PM_WALK_WALLJUMP_HEIGHT_DELTA 18.0f
#define PM_WALK_WALLJUMP_NEAR_DAMP 0.65f
#define PM_WALK_WALLJUMP_AIR_DAMP 0.5f
#define PM_WALK_OVERBOUNCE 1.001f
#define PM_WALK_STAND_ACCELERATE 9.0f
#define PM_WALK_CROUCH_ACCELERATE 12.0f
#define PM_WALK_PRONE_ACCELERATE 19.0f
#define PM_WALK_SLICK_ACCELERATE 1.0f
#define PM_WALK_LAND_ACCELERATE_SCALE 0.25f

enum {
    PM_WALK_WALLJUMP_NEAR_TIME = 1800,
    PM_WALK_WALLJUMP_AIR_TIME = 1200
};

/*
 * Complete grounded movement step. The two authoritative Windows bodies are
 * instruction-identical apart from relocated globals and callees:
 *
 *   uo_cgame_mp_x86.dll  0x300091e0..0x30009652
 *   uo_game_mp_x86.dll   0x20008f90..0x20009402
 *
 * Linux game retains the same state machine at RVA 0x00024b7c. Its compiler
 * calls PM_ClipVelocity where Windows inlines it. The only behavior-relevant
 * realization differences are the wish-vector operand order, the spill of the
 * normalized wish length, the binary64 glibc-sqrt boundary, and the final dot
 * product order. Those expressions alone select a platform realization.
 */
void PM_WalkMove(void)
{
    int32_t lane;
    float forwardMove, rightMove, commandScale, wishSpeed, acceleration, speed, projection;
    vec3_t wishVelocity, wishDirection, originalVelocity;
    usercmd_t command;
    effectiveStance_t stance;
    qboolean preserveSpeed;

    if ((pm->ps->playerStateFlags & PMF_WALLJUMP) != 0) {
        if (pm->ps->pmTime > PM_WALK_WALLJUMP_NEAR_TIME) {
            pm->ps->playerStateFlags &= ~(uint32_t)PMF_WALLJUMP;
            pm->ps->jumpOriginZ = 0.0f;
            lane = 0;
            for (; lane < 3; ++lane) {
                pm->ps->velocity[lane] *= PM_WALK_WALLJUMP_NEAR_DAMP;
            }
        } else if (pm->ps->pmTime == 0) {
            if (pm->ps->psOrigin[2] < pm->ps->jumpOriginZ + PM_WALK_WALLJUMP_HEIGHT_DELTA) {
                pm->ps->pmTime = PM_WALK_WALLJUMP_NEAR_TIME;
                lane = 0;
                for (; lane < 3; ++lane) {
                    pm->ps->velocity[lane] *= PM_WALK_WALLJUMP_NEAR_DAMP;
                }
            } else {
                pm->ps->pmTime = PM_WALK_WALLJUMP_AIR_TIME;
                lane = 0;
                for (; lane < 3; ++lane) {
                    pm->ps->velocity[lane] *= PM_WALK_WALLJUMP_AIR_DAMP;
                }
            }
        }
    }

    if (PM_CheckJump() != qfalse) {
        PM_AirMove();
        pm->ps->lastJumpCommandTime = pm->command.commandTime;
        return;
    }

    PM_Friction();

    forwardMove = (float)pm->command.forwardmove;

    rightMove = (float)pm->command.rightmove;
    command = pm->command;
    commandScale = PM_CmdScale_Walk(&command);

    /* MSVC inlines these two calls and folds Y/X/Z, whereas the retained
     * standalone Windows PM_ClipVelocity body folds Y/Z/X. Preserve the
     * caller's actual instruction graph rather than substituting the callee's
     * near-equivalent graph. It also reuses one normal.z*0 result across both
     * projections. */
    pml.forward[2] = 0.0f;
    pml.right[2] = 0.0f;
    PM_ClipVelocity(pml.forward, pml.groundTrace.normal, pml.forward, PM_WALK_OVERBOUNCE);
    PM_ClipVelocity(pml.right, pml.groundTrace.normal, pml.right, PM_WALK_OVERBOUNCE);
    (void)VectorNormalize(pml.forward);
    (void)VectorNormalize(pml.right);

    lane = 0;
    for (; lane < 3; ++lane) {
        wishVelocity[lane] = pml.forward[lane] * forwardMove + pml.right[lane] * rightMove;
    }

    wishDirection[0] = wishVelocity[0];
    wishDirection[1] = wishVelocity[1];
    wishDirection[2] = wishVelocity[2];

    wishSpeed = VectorNormalize(wishDirection);
    wishSpeed *= commandScale;

    stance = PM_GetEffectiveStance(pm->ps);

    if ((pml.groundTrace.surfaceFlags & SURF_SLICK) != 0 ||
        (pm->ps->playerStateFlags & PMF_NO_GROUNDFRICTION) != 0) {
        acceleration = PM_WALK_SLICK_ACCELERATE;
    } else if (stance == EFFECTIVE_STANCE_PRONE) {
        acceleration = PM_WALK_PRONE_ACCELERATE;
    } else if (stance == EFFECTIVE_STANCE_CROUCH) {
        acceleration = PM_WALK_CROUCH_ACCELERATE;
    } else {
        acceleration = PM_WALK_STAND_ACCELERATE;
    }

    if ((pm->ps->playerStateFlags & PMF_LAND_STUN) != 0) {
        acceleration *= PM_WALK_LAND_ACCELERATE_SCALE;
    }

    PM_Accelerate(wishDirection, wishSpeed, acceleration);

    if ((pml.groundTrace.surfaceFlags & SURF_SLICK) != 0 ||
        (pm->ps->playerStateFlags & PMF_NO_GROUNDFRICTION) != 0) {
        pm->ps->velocity[2] -= pm->ps->gravity * pml.frametime;
    }

    /* Written as the C++ <math.h> sqrtf body spells it, parenthesized
     * whole: MSVC then keeps the root on the x87 stack (FSTP ST(3), then the
     * float store), as retail; the unparenthesized cast stores the root first. */
    speed = ((float)sqrt((double)(pm->ps->velocity[0] * pm->ps->velocity[0] + pm->ps->velocity[1] * pm->ps->velocity[1] + pm->ps->velocity[2] * pm->ps->velocity[2])));
    originalVelocity[0] = pm->ps->velocity[0];
    originalVelocity[1] = pm->ps->velocity[1];
    originalVelocity[2] = pm->ps->velocity[2];

    /* This call is also inlined by MSVC and folds Z/Y/X. */
    PM_ClipVelocity(pm->ps->velocity, pml.groundTrace.normal, pm->ps->velocity, PM_WALK_OVERBOUNCE);

    projection = originalVelocity[0] * pm->ps->velocity[0] + originalVelocity[1] * pm->ps->velocity[1] + originalVelocity[2] * pm->ps->velocity[2];
    preserveSpeed = projection > 0.0f ? qtrue : qfalse;

    if (preserveSpeed != qfalse) {
        (void)VectorNormalize(pm->ps->velocity);
        lane = 0;
        for (; lane < 3; ++lane) {
            pm->ps->velocity[lane] = speed * pm->ps->velocity[lane];
        }
    }

    if (pm->ps->velocity[0] != 0.0f || pm->ps->velocity[1] != 0.0f) {
        PM_StepSlideMove(0);
    }
    PM_SetMovementDir();
}

#ifdef __cplusplus
}
#endif
