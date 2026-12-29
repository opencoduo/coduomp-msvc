// Source: uo_cgame_mp_x86.dll 0x30004da0..0x300055a4
//
// BG_Player_DoControllersInternal builds the six spine-control angles followed by the
// tag_origin angle and offset targets consumed by BG_Player_DoControllers.
//
// The Mac BG_Player_DoControllersInternal has the same view, vehicle, lean,
// condition, and angle-normalization call pattern and is called by the matching
// BG_Player_DoControllers wrapper, resolving the source name.
// Windows game 0x20004d80 has the same arithmetic and state reads as cgame
// after relocation; both read vehicleAnimState at entityState_t +0x88. Linux
// game RVA 0x1e761 retains the same decisions, with two compiler-visible
// arithmetic differences: its lean scaling remains
// `(lean * 50) * factor`, and its FSINCOS input uses binary64 pi/180 constants.
// The cgame-only debug controller sine modes (debug values 4..6) do not
// occur in the game body.
// Linux also retains the five-argument internal interface, two AnglesSubtract
// calls, and a six-vector temporary array copied to the output in a final loop.

#include "bg_animation.h"
#include "bg_animation_services.h"
#include "bg_vehicle.h"

#include "math/q_math.h"

#include <math.h>
#include <stdint.h>

#define PLAYER_LEAN_SWING_FRACTION 0.925f

#ifdef BG_CONTROLLER_DEBUG_VALUE
#pragma intrinsic(sin)

/* cgame-only controller diagnostic: debug values 4..6 swing the spine
 * controllers by a per-client sine of the animation clock.  The game twin
 * (0x20004d80) has no such modes; only the cgame binding defines the hooks. */
enum {
    PLAYER_CONTROLLER_DEBUG_SWING_ADD = 4,
    PLAYER_CONTROLLER_DEBUG_SWING_TOP = 5,
    PLAYER_CONTROLLER_DEBUG_SWING_ALL = 6
};
#define PLAYER_CONTROLLER_DEBUG_SWING(clientNum) \
    ((float)sin((float)BG_CONTROLLER_DEBUG_TIME() * 0.003f + (float)(clientNum)) * 45.0f)
#endif

void BG_Player_DoControllersInternal(void *dobjOwner, const entityState_t *entity,
                                     uint32_t *partBits, clientInfo_t *anim, vec3_t out[8])
{
    vec3_t originAngles;
    vec3_t baseAngles;
    vec3_t viewAngles;
    vec3_t originOffset;
    vec3_t spine[CLIENT_INFO_SPINE_CONTROL_COUNT];
#ifdef BG_CONTROLLER_DEBUG_VALUE
    int clientNum = entity->clientNum;
#endif

    originAngles[0] = originAngles[1] = originAngles[2] = 0.0f;
    baseAngles[0] = baseAngles[1] = baseAngles[2] = 0.0f;
    viewAngles[0] = anim->viewPitch;
    viewAngles[1] = anim->viewYaw;
    viewAngles[2] = anim->viewRoll;
    originAngles[1] = anim->legsYawAngle;
    baseAngles[1] = anim->torsoYawAngle;
    /* 0x30004def..0x30004ead: vehicle/turret override selection. */
    if ((entity->eFlags & EF_IN_VEHICLE) != 0) {
        originAngles[0] = anim->turretOverrideAngles[0];
        originAngles[1] = anim->turretOverrideAngles[1];
        originAngles[2] = anim->turretOverrideAngles[2];

        if (entity->weapon != 0 &&
            BG_AllowPlayerWeaponAtVehiclePos(
                (vehicle_type_t)((entity->vehicleAnimState & VEHICLE_ANIM_STATE_TYPE_MASK) >> VEHICLE_ANIM_STATE_TYPE_SHIFT),
                (entity->vehicleAnimState & VEHICLE_ANIM_STATE_POS_MASK) >> VEHICLE_ANIM_STATE_POS_SHIFT)) {
            baseAngles[0] = anim->viewPitch;
            baseAngles[1] = anim->viewYaw;
            baseAngles[2] = anim->viewRoll;
            viewAngles[0] = anim->viewPitch;
            viewAngles[1] = anim->viewYaw;
            viewAngles[2] = anim->viewRoll;
        } else {
            baseAngles[0] = originAngles[0];
            baseAngles[1] = originAngles[1];
            baseAngles[2] = originAngles[2];
            viewAngles[0] = anim->viewPitch;
            viewAngles[1] = anim->viewYaw;
            viewAngles[2] = anim->viewRoll;
        }

        viewAngles[1] = AngleSubtract(viewAngles[1], baseAngles[1]);
        if (viewAngles[1] > 90.0f) {
            viewAngles[1] = 180.0f - viewAngles[1];
        } else if (viewAngles[1] < -90.0f) {
            viewAngles[1] = -180.0f - viewAngles[1];
        }
        viewAngles[1] = AngleNormalize180(viewAngles[1] + baseAngles[1]);
    }
    if ((entity->eFlags & EF_IN_VEHICLE) == 0 && (BG_GetConditionValue(anim, ANIM_COND_MOVETYPE, qfalse) & BG_ANIM_CLIMB_MOVE_TYPE_MASK) == 0) {
        /* 0x30004ec4: the raw leanAngle load precedes the prone-flag branch,
         * so baseAngles[0] picks it up even when the prone flag is clear. */
        baseAngles[0] = anim->leanAngle;
        if ((entity->eFlags & EF_PRONE) != 0) {
            /* 0x30004ed6..0x30004f07: TEST AH,0x41 admits only a strictly
             * positive normalized value to the 1/2 branch.  Zero, negative,
             * and unordered values use 1/4. */
            baseAngles[0] = AngleNormalize180(baseAngles[0]);
            if (baseAngles[0] > 0.0f) {
                baseAngles[0] *= 0.5f;
            } else {
                baseAngles[0] *= 0.25f;
            }
        }
    }

    /* 0x30004f0f..0x30004f49: the four live wrapped deltas. LTCG eliminates
     * the two roll results overwritten by lean shaping below. */
    AnglesSubtract(viewAngles, baseAngles, viewAngles);
    AnglesSubtract(baseAngles, originAngles, baseAngles);

    if ((entity->eFlags & EF_IN_VEHICLE) != 0) {
        originAngles[0] = originAngles[1] = originAngles[2] = 0.0f;
    }

    /* 0x30004f62..0x30004fe4: signed lean shaping and tag-origin defaults. */
    /* Stock snapshots this field before evaluating the lean curve. */
    originOffset[0] = 0.0f;
    originOffset[1] = 0.0f;
    originOffset[2] = entity->viewAngles[0];
    {
        /* Windows inlines GetLeanFraction as integer sign clear plus FSUB/FMUL;
         * Linux calls the same shared leaf and spills its binary32 return. */
        const float leanPhase = GetLeanFraction(anim->leanFraction);
        baseAngles[2] = leanPhase * (50.0f * PLAYER_LEAN_SWING_FRACTION);
        viewAngles[2] = leanPhase * (50.0f * PLAYER_LEAN_SWING_FRACTION);
        /* 0x30004fb5..0x30004fc5: FMUL 2.5f then FSUBR from the 0.0f constant --
         * 0 - x, not a negated-constant multiply (matches the zero-sign edge). */
        originOffset[1] -= leanPhase * 2.5f;

        if ((entity->eFlags & EF_DEAD) == 0 && (entity->eFlags & EF_IN_VEHICLE) == 0) {
            /* 0x30004fe0: the wrapped legs-versus-view delta replaces
             * originAngles[1] itself (out[6][1]); originOffset[0] stays zero on
             * this path. */
            originAngles[1] = AngleSubtract(originAngles[1], anim->viewYaw);
        }

        if ((entity->eFlags & EF_PRONE) != 0) {
            /* 0x30004ffe..0x30005210: prone spine and tag-origin shaping. */
            if (leanPhase != 0.0f) {
                viewAngles[2] *= 0.5f;
            }

            originAngles[0] += entity->viewAngles[1];
            /* FMUL pi and FDIV 180 are one 53-bit chain before the float spill
             * consumed by FSINCOS. */
            {
                const float yawRadians = baseAngles[1] * 3.1415927f / 180.0f;
                float yawCos;
                float yawSin;
                BG_SinCos(yawRadians, &yawSin, &yawCos);
                /* MSVC shares the two 1-yawCos expressions through the cosine
                 * float slot (game RVA 0x5041..0x5045; cgame 0x506f). */
                originOffset[0] += (1.0f - yawCos) * -24.0f;
                originOffset[1] -= yawSin * 12.0f;
                /* FMUL remains in ST0 for the comparison; do not round a tiny product
                 * to binary32 before deciding its sign. */
                if (yawSin * leanPhase > 0.0f) {
                    originOffset[1] += (1.0f - yawCos) * -leanPhase * 16.0f;
                }

                spine[0][0] = 0.0f;
                spine[0][1] = baseAngles[2] * -1.2f;
                spine[0][2] = baseAngles[2] * 0.30000001f;
#ifdef BG_CONTROLLER_DEBUG_VALUE
                if (BG_CONTROLLER_DEBUG_VALUE() == PLAYER_CONTROLLER_DEBUG_SWING_ADD) {
                    spine[0][0] += PLAYER_CONTROLLER_DEBUG_SWING(clientNum);
                } else if (BG_CONTROLLER_DEBUG_VALUE() == PLAYER_CONTROLLER_DEBUG_SWING_ALL) {
                    spine[0][0] -= PLAYER_CONTROLLER_DEBUG_SWING(clientNum);
                } else
#endif
                if (entity->viewAngles[1] != 0.0f || entity->viewAngles[2] != 0.0f) {
                    spine[0][0] += AngleSubtract(entity->viewAngles[1], entity->viewAngles[2]);
                }
                spine[1][0] = 0.0f;
                /* 0x300051d2/0x300051e4: MSVC reuses the baseAngles[2] * 0.2f product,
                 * rounding it to a float slot before the yaw subtraction. Linux retains
                 * both products in this source form. */
                spine[1][1] = baseAngles[1] * 0.1f - baseAngles[2] * 0.2f;
                spine[1][2] = baseAngles[2] * 0.2f;
                spine[2][0] = baseAngles[0];
                /* 0x300051fa multiplies baseAngles[2] by the .rdata -1.0f at 0x3007bdb0
                 * before the subtract, i.e. spine2Yaw adds the full lean swing. */
                spine[2][1] = baseAngles[1] * 0.80000001f - baseAngles[2] * -1.0f;
                spine[2][2] = baseAngles[2] * -0.2f;
                }
    } else {
            /* 0x30005215..0x300053df: standing/crouched stance-dependent scaling. */
            if (leanPhase != 0.0f) {
                if ((entity->eFlags & EF_CROUCHING) != 0) {
                    if (leanPhase > 0.0f) {
                        baseAngles[2] *= 1.5f;
                        viewAngles[2] *= 1.5f;
                    } else {
                        baseAngles[2] *= 1.25f;
                        viewAngles[2] *= 1.25f;
                    }
                } else {
                    if (leanPhase > 0.0f) {
                        baseAngles[2] *= 0.80000001f;
                        viewAngles[2] *= 0.80000001f;
                    } else {
                        baseAngles[2] *= 1.25f;
                        viewAngles[2] *= 1.25f;
                    }
                }
            }

            originAngles[2] += leanPhase * 3.7500002f;
            spine[0][0] = baseAngles[0] * 0.2f;
            spine[0][1] = baseAngles[1] * 0.40000001f;
            spine[0][2] = baseAngles[2] * 0.5f;
#ifdef BG_CONTROLLER_DEBUG_VALUE
            if (BG_CONTROLLER_DEBUG_VALUE() == PLAYER_CONTROLLER_DEBUG_SWING_ADD) {
                spine[0][0] += PLAYER_CONTROLLER_DEBUG_SWING(clientNum);
            } else if (BG_CONTROLLER_DEBUG_VALUE() == PLAYER_CONTROLLER_DEBUG_SWING_ALL) {
                spine[0][0] -= PLAYER_CONTROLLER_DEBUG_SWING(clientNum);
            } else
#endif
            if (entity->viewAngles[1] != 0.0f || entity->viewAngles[2] != 0.0f) {
                spine[0][0] += AngleSubtract(entity->viewAngles[1], entity->viewAngles[2]);
            }
            spine[1][0] = baseAngles[0] * 0.30000001f;
            spine[1][1] = baseAngles[1] * 0.40000001f;
            spine[1][2] = baseAngles[2] * 0.5f;
            spine[2][0] = baseAngles[0] * 0.5f;
            spine[2][1] = baseAngles[1] * 0.2f;
            spine[2][2] = baseAngles[2] * -0.60000002f;
        }

        spine[3][0] = viewAngles[0] * 0.30000001f;
        spine[3][1] = viewAngles[1] * 0.30000001f;
        spine[3][2] = 0.0f;
        spine[4][0] = viewAngles[0] * 0.69999999f;
        spine[4][1] = viewAngles[1] * 0.69999999f;
        spine[4][2] = viewAngles[2] * -0.30000001f;
        spine[5][0] = spine[5][1] = spine[5][2] = 0.0f;
#ifdef BG_CONTROLLER_DEBUG_VALUE
        if (BG_CONTROLLER_DEBUG_VALUE() == PLAYER_CONTROLLER_DEBUG_SWING_TOP) {
            spine[5][0] = PLAYER_CONTROLLER_DEBUG_SWING(clientNum);
        } else if (BG_CONTROLLER_DEBUG_VALUE() == PLAYER_CONTROLLER_DEBUG_SWING_ALL) {
            spine[5][0] = PLAYER_CONTROLLER_DEBUG_SWING(clientNum);
        } else
#endif
        if (entity->viewAngles[2] != 0.0f || entity->viewAngles[1] != 0.0f) {
            spine[5][0] = AngleSubtract(entity->viewAngles[2], entity->viewAngles[1]);
        }
        {
            int32_t i = 0;
            for (; i < CLIENT_INFO_SPINE_CONTROL_COUNT; ++i) {
                out[i][0] = spine[i][0];
                out[i][1] = spine[i][1];
                out[i][2] = spine[i][2];
            }
        }
        out[6][0] = originAngles[0];
        out[6][1] = originAngles[1];
        out[6][2] = originAngles[2];
        out[7][0] = originOffset[0];
        out[7][1] = originOffset[1];
        out[7][2] = originOffset[2];
    }
}
