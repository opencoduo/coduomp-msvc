// Sources: uo_cgame_mp_x86.dll 0x30009d30..0x3000a133,
//          uo_game_mp_x86.dll  0x20009ae0..0x20009ef5,
//          game.mp.uo.i386.so  0x00025cb4..0x000262b6
//
// PM_CrashLand -- process a pmove landing, including fall damage, landing stun,
// animation, velocity damping, and predictable landing events. The assigned
// G_SpawnTurret name is a size-only collision with a server function and is
// rejected: this body operates exclusively on player-state/pmove landing state.
//
// ABI: cdecl, no arguments; all state comes from pm and pml. Windows retains
// the initial fall-height solve as one live x87 chain under PC=53. Linux stores
// the named intermediates to binary32 and calls its binary64 libm sqrt under
// PC=64. Those Linux differences are corroborating evidence; this independent
// reference targets the Windows bodies. The invalid-threshold warning exists
// only in the game modules (the cgame images lack both the call and its
// string), so it is a module binding.

#include "bg_pmove.h"
#include "bg_pmove_services.h"

#include "bg_player_state.h"

#include <math.h>
#include <stdint.h>

void Com_Printf(const char *format, ...);


#define PM_CRASH_DAMAGE_SCALE                100.0f
#define PM_CRASH_WATERLEVEL_TWO_SCALE        0.5f
#define PM_CRASH_EVENT_HEIGHT_BASE           12.0f
#define PM_CRASH_EVENT_HEIGHT_SCALE          0.03846154f
#define PM_CRASH_EVENT_PARM_BIAS             1.0f
#define PM_CRASH_EVENT_PARM_SCALE            4.0f
#define PM_CRASH_EVENT_PARM_MAX              24
#define PM_CRASH_MINOR_HEIGHT                4.0f
#define PM_CRASH_MEDIUM_HEIGHT               8.0f
#define PM_CRASH_VELOCITY_DAMP               0.67000002f
#define PM_CRASH_STUN_DAMAGE_MSEC            35
#define PM_CRASH_STUN_BASE_MSEC              500
#define PM_CRASH_STUN_RAMP_END_MSEC          1500
#define PM_CRASH_STUN_MAX_MSEC               2000
#define PM_CRASH_STUN_SPEED_HIGH             0.5f
#define PM_CRASH_STUN_SPEED_LOW              0.2f
#define PM_CRASH_STUN_MSEC_TO_SEC            0.001f
#define PM_CRASH_STUN_SPEED_SPAN             0.30000001f

enum {
    PM_CRASH_WATERLEVEL_TWO = 2,
    PM_CRASH_WATERLEVEL_FULL = 3
};

void PM_CrashLand(void)
{
    float gravity;
    float previousVerticalVelocity;
    /* The whole fall-height solve (0x30009d47..0x30009db7) is ONE x87 chain: the
     * DLL never stores displacement, discriminant, impactTime or landingVelocity to
     * a float slot -- discriminant is compared in-register (FCOM 0.0 at 0x30009d77),
     * and landingVelocity is kept on the stack for the debug print. Only gravity
     * (FST-kept at [ESP+8]) and fallHeight (FSTP [ESP+4] at 0x30009db7) have
     * binary32 stores. Ordinary float locals under the period compiler must
     * retain this live evaluation; their declarations alone do not require
     * extra binary32 stores. */
    float landingVelocity;
    float fallHeight;
    float speedScale;
    int32_t fallDamage;
    int32_t landingEventParm;

    /* 0x30009d3a: fully submerged players take no landing action. */
    if (pm->waterlevel == PM_CRASH_WATERLEVEL_FULL) {
        return;
    }

    /*
     * 0x30009d47..0x30009db7: solve z(t)=currentZ for constant acceleration
     * -gravity, retain the downward landing-speed magnitude, then convert its
     * kinetic term to an equivalent fall height. The discriminant comparison is
     * strictly `< 0`; unordered values continue, matching the x87 branch.
     */
    previousVerticalVelocity = pml.previousVelocity[2];
    gravity = pm->ps->gravity;
    {
        const float negativeGravity = -gravity;
        const float halfNegativeGravity = 0.5f * negativeGravity;
        const float fallDistance = pml.previousOrigin[2] - pm->ps->psOrigin[2];
        const float discriminant = previousVerticalVelocity * previousVerticalVelocity - (fallDistance * halfNegativeGravity) * 4.0f;

        if (discriminant < 0.0f) {
            return;
        }

        /* Use the double sqrt interface; the float overload spills live inputs. */
        {
            const float impactTime = (-previousVerticalVelocity - sqrt((double)discriminant)) / (halfNegativeGravity + halfNegativeGravity);
            landingVelocity = -1.0f * (previousVerticalVelocity + impactTime * negativeGravity);
            /* 0x30009daf reloads the rounded FST copy of gravity for this denominator. */
            fallHeight = (landingVelocity * landingVelocity) / (2.0f * gravity);

            if (pm->debugMove != 0) {
                Com_Printf("landing vel: %.1f fall height: %.1f\n",
                           (double)landingVelocity, (double)fallHeight);
            }

            /*
             * 0x30009de2..0x30009e87: map the configured [min,max] fall-height envelope
             * to integer damage [0,100]. Invalid thresholds also print a warning;
             * excluded pmTypes and the no-fall-damage state suppress the result.
             */
            if (bg_fallDamageMaxHeight.value <= bg_fallDamageMinHeight.value || bg_fallDamageMinHeight.value < 0.0f) {
                BG_PM_FALL_DAMAGE_WARNING("bg_fallDamageMaxHeight and bg_fallDamageMinHeight have bad values\n");
                fallDamage = 0;
            } else if (fallHeight <= bg_fallDamageMinHeight.value || (pml.groundTrace.surfaceFlags & SURF_NODAMAGE) != 0 || pm->ps->pmType >= PM_TYPE_DEAD) {
                fallDamage = 0;
            } else if (fallHeight >= bg_fallDamageMaxHeight.value) {
                fallDamage = 100;
            } else {
                fallDamage = (int32_t)((fallHeight - bg_fallDamageMinHeight.value) / (bg_fallDamageMaxHeight.value - bg_fallDamageMinHeight.value) * PM_CRASH_DAMAGE_SCALE);
                if (fallDamage < 0) {
                    fallDamage = 0;
                } else if (fallDamage > 100) {
                    fallDamage = 100;
                }
            }

            /* 0x30009e8b..0x30009ea3: waist-deep water halves and re-rounds damage. */
            if (pm->waterlevel == PM_CRASH_WATERLEVEL_TWO) {
                /* fallDamage enters via bare FILD (0x30009e94) -- no (float) cast. */
                fallDamage = (int32_t)(fallDamage * PM_CRASH_WATERLEVEL_TWO_SCALE);
            }

            /* 0x30009ea5..0x30009ee7: derive the capped landing-event parameter. */
            if (fallHeight <= PM_CRASH_EVENT_HEIGHT_BASE) {
                landingEventParm = 0;
            } else {
                landingEventParm = (int32_t)(((fallHeight - PM_CRASH_EVENT_HEIGHT_BASE) * PM_CRASH_EVENT_HEIGHT_SCALE + PM_CRASH_EVENT_PARM_BIAS) * PM_CRASH_EVENT_PARM_SCALE);
                if (landingEventParm > PM_CRASH_EVENT_PARM_MAX) {
                    landingEventParm = PM_CRASH_EVENT_PARM_MAX;
                }
            }

            if (fallDamage != 0) {
                /*
                 * 0x30009eef..0x30009f55: when no legs animation is active, choose and
                 * run one matching command from landing event list 5.
                 */
                playerState_t *landingAnimPs = pm->ps; /* 0x30009ef0 reload. */
                if (landingAnimPs->legsTimer == 0) {
                    /* Linux retains this source-level call. Both Windows optimizers
                     * inline BG_AnimScriptEvent's event-list selection here. */
                    BG_AnimScriptEvent(landingAnimPs, ANIM_EVENT_LAND,
                                       qfalse, qtrue);
                }

                if (pm->debugMove != 0) {
                    Com_Printf("falling damage: %i\n", fallDamage);
                }

                if (fallDamage < 100 &&
                    ((uint8_t)pml.groundTrace.surfaceFlags & SURF_SLICK) == 0) {
                    int32_t stunTime = fallDamage * PM_CRASH_STUN_DAMAGE_MSEC +
                                       PM_CRASH_STUN_BASE_MSEC;
                    if (stunTime > PM_CRASH_STUN_MAX_MSEC) {
                        stunTime = PM_CRASH_STUN_MAX_MSEC;
                    }
                    if (stunTime <= PM_CRASH_STUN_BASE_MSEC) {
                        speedScale = PM_CRASH_STUN_SPEED_HIGH;
                    } else if (stunTime >= PM_CRASH_STUN_RAMP_END_MSEC) {
                        speedScale = PM_CRASH_STUN_SPEED_LOW;
                    } else {
                        /* stunTime enters via bare FILD (0x30009fd4) -- no (float) cast;
                         * 500 stays the float constant the FSUB 500.0f loads. */
                        const float stunSeconds = (stunTime - (float)PM_CRASH_STUN_BASE_MSEC) * PM_CRASH_STUN_MSEC_TO_SEC;
                        speedScale = PM_CRASH_STUN_SPEED_HIGH - stunSeconds * PM_CRASH_STUN_SPEED_SPAN;
                    }

                    if (pm->debugMove > 1) {
                        Com_Printf("landing stun time: %i speed mult: %.2f\n",
                                   stunTime, (double)speedScale);
                    }

                    pm->ps->pmTime = stunTime;
                    pm->ps->playerStateFlags |= PMF_LAND_STUN;
                    pm->ps->velocity[0] = speedScale * pm->ps->velocity[0];
                    pm->ps->velocity[1] = speedScale * pm->ps->velocity[1];
                    pm->ps->velocity[2] = speedScale * pm->ps->velocity[2];
                } else {
                    pm->ps->velocity[0] *= PM_CRASH_VELOCITY_DAMP;
                    pm->ps->velocity[1] *= PM_CRASH_VELOCITY_DAMP;
                    pm->ps->velocity[2] *= PM_CRASH_VELOCITY_DAMP;
                }

                {
                    int32_t event = PM_DamageLandingForSurface();
                    BG_AddPredictableEventToPlayerstate(event, fallDamage, pm->ps);
                }
                return;
            }

            /*
             * 0x3000a08c..0x3000a11c: non-damaging landings select three height bands.
             * The smallest two use PM_AddEvent (implicit parm 0); the >=12-unit family
             * damps velocity and appends the explicit landingEventParm.
             */
            if (!(fallHeight > PM_CRASH_MINOR_HEIGHT)) {
                return;
            }
            if (fallHeight < PM_CRASH_MEDIUM_HEIGHT) {
                PM_AddEvent(PM_LightLandingForSurface());
                return;
            }
            if (fallHeight < PM_CRASH_EVENT_HEIGHT_BASE) {
                PM_AddEvent(PM_MediumLandingForSurface());
                return;
            }

            pm->ps->velocity[0] *= PM_CRASH_VELOCITY_DAMP;
            pm->ps->velocity[1] *= PM_CRASH_VELOCITY_DAMP;
            pm->ps->velocity[2] *= PM_CRASH_VELOCITY_DAMP;
            {
                int32_t event = PM_HardLandingForSurface();
                BG_AddPredictableEventToPlayerstate(event, landingEventParm, pm->ps);
            }
        }
    }
}
