#include "bg_pmove.h"

#include "bg_weapon.h"
#include "qcommon/entity_event_types.h"
#include "math/q_math.h"

#include <stddef.h>
#include <stdint.h>

enum {
    ADS_POINT_CONTENTS_MASK = 0x00404000u,
    ADS_POINT_CONTENTS_CROUCH = 0x00400000u,
    VEHICLE_POSITION_ADS_SNAP = 1
};

/*
 * Complete ADS-request and ADS-fraction state cluster.  The authoritative
 * Windows cgame/game bodies are instruction-identical apart from globals,
 * relocations, and callee addresses:
 *
 *   PM_UpdateAimDownSightFlag  0x30011b60 / 0x20011aa0
 *   PM_ClearAimDownSightFlag   0x30011f40 / 0x20011e80
 *   PM_UpdateAimDownSightLerp  0x30011f50 / 0x20011e90
 *
 * The Linux game bodies at RVAs 0x00032c0b, 0x0003346f, and 0x0003349e
 * preserve the same decisions. Their unoptimized bodies expose calls which
 * MSVC inlined. The probe's Z sum is stored before the final addition on Linux;
 * Windows keeps the sum live through that addition. This reference uses the
 * original compiler's native float evaluation and binary32 destination stores.
 */

void PM_UpdateAimDownSightFlag(void)
{
    if ((pm->ps->playerStateFlags & PMF_FOLLOW) != 0) {
        return;
    }

    if (pm->ps->pmType < PM_TYPE_DEAD &&
        (pm->command.buttons & PM_BUTTON_ADS) != 0 &&
        (pm->ps->entityStateFlags & EF_IN_VEHICLE) != 0) {
        pm->ps->playerStateFlags |= PMF_ADS;
    } else if (pm->ps->pmType < PM_TYPE_DEAD &&
               (pm->command.buttons & PM_BUTTON_ADS) != 0 &&
               pml.weaponInfo->adsEnabled != 0 &&
               pm->ps->weaponState != WEAPON_STATE_DROPPING &&
               pm->ps->weaponState != WEAPON_STATE_RAISING &&
               pm->ps->weaponState != WEAPON_STATE_MELEE_WINDUP &&
               pm->ps->weaponState != WEAPON_STATE_MELEE_RELAX &&
               (pm->ps->weaponState != WEAPON_STATE_BREAKING_DOWN ||
                pm->ps->currentWeapon == pm->command.weapon) &&
               (pml.groundLiftFlag != 0 || pm->ps->pmType == PM_TYPE_LINKED)) {
        if (BG_GetInfoForWeapon(pm->ps->currentWeapon)->weaponClass == WEAPCLASS_LMG) {
            if ((pm->ps->playerStateFlags & PMF_ADS) == 0) {
                vec3_t yawAngles = {0.0f, pm->ps->viewAngles[1], 0.0f};
                vec3_t forward;
                vec3_t probe;
                int32_t contents;

                AngleVectors(yawAngles, forward, NULL, NULL);
                probe[0] = forward[0] * 15.0f + pm->ps->psOrigin[0];
                probe[1] = forward[1] * 15.0f + pm->ps->psOrigin[1];
                probe[2] = forward[2] * 15.0f + pm->ps->psOrigin[2];
                /* Linux stores the Z sum before this addition; MSVC keeps it live. */
                probe[2] += 1.0f;

                contents = pm->pointContents(probe, pm->ps->psClientNum, ADS_POINT_CONTENTS_MASK);
                if (contents != 0) {
                    if ((pm->ps->playerStateFlags & PMF_ADS) == 0) {
                        pm->ps->proneDirection = pm->ps->viewAngles[1];
                    }
                    pm->ps->playerStateFlags |= PMF_ADS;
                    if ((contents & ADS_POINT_CONTENTS_CROUCH) != 0) {
                        pm->ps->playerStateFlags |= PMF_DUCKED;
                        pm->ps->playerStateFlags &= ~PMF_PRONE;
                    } else {
                        pm->ps->playerStateFlags &= ~PMF_DUCKED;
                        pm->ps->playerStateFlags &= ~PMF_PRONE;
                    }
                } else if (pm->ps->serverCursorHint == CURSOR_HINT_LMG) {
                    if ((pm->ps->playerStateFlags & PMF_ADS) == 0) {
                        pm->ps->proneDirection = pm->ps->viewAngles[1];
                    }
                    pm->ps->playerStateFlags |= PMF_ADS;
                    if (pm->ps->serverCursorHintVal != 0) {
                        pm->ps->playerStateFlags |= PMF_DUCKED;
                        pm->ps->playerStateFlags &= ~PMF_PRONE;
                    } else {
                        pm->ps->playerStateFlags &= ~PMF_DUCKED;
                        pm->ps->playerStateFlags &= ~PMF_PRONE;
                    }
                } else if ((pm->ps->playerStateFlags & PMF_PRONE) != 0 ||
                           (pm->ps->groundEntityNum != ENTITYNUM_NONE &&
                            BG_CheckProneValid(pm->ps->psClientNum, pm->ps->psOrigin, pm->maxs[0],
                                               30.0f, pm->ps->viewAngles[1], &pm->ps->torsoHeight,
                                               &pm->ps->torsoPitch, &pm->ps->waistPitch, qfalse, qtrue,
                                               NULL, pm->trace3, pm->trace2, qfalse, 60.0f,
                                               qtrue, pm->entityType) != 0)) {
                    if ((pm->ps->playerStateFlags & (PMF_PRONE | PMF_ADS)) == 0) {
                        pm->ps->proneDirection = pm->ps->viewAngles[1];
                    }
                    pm->ps->playerStateFlags |= PMF_PRONE;
                    pm->ps->playerStateFlags |= PMF_ADS;
                } else if ((pm->ps->playerStateFlags & PMF_PRONE) == 0) {
                    pm->ps->playerStateFlags |= PMF_PRONE_BLOCKED;
                    if ((pm->command.wbuttons & PM_WBUTTON_STANCE_LATCH) == 0) {
                        if ((pm->ps->playerStateFlags & PMF_DUCKED) != 0) {
                            BG_AddPredictableEventToPlayerstate(EV_STANCE_FORCE_CROUCH, 0, pm->ps);
                        } else {
                            BG_AddPredictableEventToPlayerstate(EV_STANCE_FORCE_STAND, 0, pm->ps);
                        }
                    }
                }
            }
        } else if ((pm->ps->playerStateFlags & PMF_PRONE) != 0) {
            /* Both Windows modules read oldCommand.buttons but the current
             * command's movement bytes here. */
            if ((pm->oldCommand.buttons & PM_BUTTON_ADS) == 0 ||
                (pm->command.forwardmove == 0 && pm->command.rightmove == 0)) {
                pm->ps->playerStateFlags |= PMF_ADS;
                pm->ps->playerStateFlags |= PMF_PRONE_MOVEMENT_OVERRIDE;
            }
        } else {
            pm->ps->playerStateFlags |= PMF_ADS;
        }
    } else {
        pm->ps->playerStateFlags &= ~PMF_ADS;
    }

    if ((pm->ps->playerStateFlags & PMF_ADS) != 0) {
        BG_UpdateConditionValue(pm->ps->psClientNum, ANIM_COND_WEAPON_POSITION, qtrue, qtrue);
    } else {
        BG_UpdateConditionValue(pm->ps->psClientNum, ANIM_COND_WEAPON_POSITION, qfalse, qtrue);
    }
}

void PM_ClearAimDownSightFlag(void)
{
    pm->ps->playerStateFlags &= ~PMF_ADS;
}

void PM_UpdateAimDownSightLerp(void)
{
    qboolean wantAds;

    if ((pm->ps->playerStateFlags & PMF_FOLLOW) != 0) {
        return;
    }
    if (pml.weaponInfo->adsEnabled == 0 && (pm->ps->entityStateFlags & EF_IN_VEHICLE) == 0) {
        pm->ps->adsFraction = 0.0f;
        return;
    }

    wantAds = qfalse;
    if ((pm->ps->entityStateFlags & EF_IN_VEHICLE) != 0 &&
        (pm->ps->playerStateFlags & PMF_ADS) != 0) {
        wantAds = qtrue;
    } else {
        if ((pml.weaponInfo->segmentedReload == 0 &&
             pm->ps->weaponState == WEAPON_STATE_RELOADING &&
             pm->ps->weaponTime - pml.weaponInfo->reloadLoopTime > 0 &&
             pml.weaponInfo->weaponClass != WEAPCLASS_LMG) ||
            (pml.weaponInfo->segmentedReload != 0 &&
             pml.weaponInfo->weaponClass != WEAPCLASS_LMG &&
             (pm->ps->weaponState == WEAPON_STATE_RELOADING ||
              pm->ps->weaponState == WEAPON_STATE_RELOADING_INTERRUPT ||
              pm->ps->weaponState == WEAPON_STATE_RELOAD_START ||
              pm->ps->weaponState == WEAPON_STATE_RELOAD_START_INTERRUPT ||
              (pm->ps->weaponState == WEAPON_STATE_RELOAD_END &&
               pm->ps->weaponTime - pml.weaponInfo->reloadLoopTime > 0))) ||
            (pml.weaponInfo->adsRaiseEnabled == 0 && pm->ps->weaponState == WEAPON_STATE_RECHAMBERING)) {
            wantAds = qfalse;
        } else if ((pm->ps->playerStateFlags & PMF_ADS) != 0) {
            wantAds = qtrue;
        }
    }

    if (pml.weaponInfo->adsFireDelayEnabled != 0 && pm->ps->weaponDelay != 0 &&
        pm->ps->weaponState == WEAPON_STATE_FIRING) {
        wantAds = qtrue;
    }

    if ((wantAds != qfalse && pm->ps->adsFraction == 1.0f) ||
        (wantAds == qfalse && pm->ps->adsFraction == 0.0f)) {
        return;
    }

    if ((pm->ps->entityStateFlags & EF_IN_VEHICLE) != 0 &&
        pm->ps->vehiclePosition == VEHICLE_POSITION_ADS_SNAP) {
        if (wantAds != qfalse) {
            pm->ps->adsFraction = 1.0f;
        } else {
            pm->ps->adsFraction = 0.0f;
        }
    } else if (wantAds != qfalse) {
        pm->ps->adsFraction += pml.msec * pml.weaponInfo->adsFireDelayRate;
    } else {
        pm->ps->adsFraction -= pml.msec * pml.weaponInfo->adsFireDelayOutRate;
    }

    if (pm->ps->adsFraction >= 1.0f) {
        pm->ps->adsFraction = 1.0f;
    } else if (pm->ps->adsFraction <= 0.0f) {
        pm->ps->adsFraction = 0.0f;
    }
}
