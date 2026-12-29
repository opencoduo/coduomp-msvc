#include "../client_recovered.h"
// Source: uo_cgame_mp_x86.dll 0x30044ce0..0x30045063
//
// Construct stance/speed-driven weapon movement angles, smooth the persistent
// three-axis state toward them, and attenuate the result through the first half
// of the ADS transition. Exact original symbol is unresolved; the role-based
// name follows the sole caller at 0x30045070.

#include <stdlib.h>

enum {
    CG_WEAPON_STANCE_CROUCH = 0x20,
    CG_WEAPON_STANCE_PRONE = 0x40
};

/*
 * 0x30044ce0..0x30045062. The fraction is stored, then clamped with the
 * period min/max macros (0 > f, 1 < f, 0 > f again), as the BG angles twin
 * does. The view-height offset arms each add their own cvar bias (Mac shape);
 * MSVC merges the tails. The smoothing loop walks the weapon-position state
 * through a pointer, which keeps it rolled (byte-offset ECX, cmp 0xc) where
 * direct cg.weaponPosition accesses are unrolled by LTCG. Each prone arm
 * converts the frame time itself, so the FILD follows the prone compare.
 * The minimum step is frameTime * 0.001f * 0.1f, folded to the .rdata dword
 * 0x38d1b718 (0x3007bd90; -0x3007bd8c), one ulp above 0.0001f.
 */
void CG_CalculateWeaponPosition_BasePosition_movement(vec3_t angles)
{
    vec3_t target;
    float threshold;
    float factor;
    cgWeaponPositionState_t *wp;
    int i;

    if (cg.predictedPlayerState.playerStateFlags & PMF_SPRINTING) {
        threshold = cg_gun_move_minspeed.value + cg.currentWeaponInfo->moveThresholdAlt;
    } else if (cg.predictedPlayerEntity.currentState.eFlags & CG_WEAPON_STANCE_PRONE) {
        threshold = cg_gun_move_minspeed.value + cg.currentWeaponInfo->moveThresholdProne;
    } else if (cg.predictedPlayerEntity.currentState.eFlags & CG_WEAPON_STANCE_CROUCH) {
        threshold = cg_gun_move_minspeed.value + cg.currentWeaponInfo->moveThresholdCrouch;
    } else {
        threshold = cg_gun_move_minspeed.value + cg.currentWeaponInfo->moveThresholdStand;
    }

    if (cg.xyspeed > threshold && cg.predictedPlayerState.weaponState != WEAPON_STATE_RELOADING) {
        factor = (cg.xyspeed - threshold) / (cg.predictedPlayerState.speed - threshold);
        factor = min(1.0f, max(0.0f, factor));

        if (cg.predictedPlayerState.playerStateFlags & PMF_SPRINTING) {
            target[0] = factor * cg.currentWeaponInfo->sprintMove[0];
            target[1] = factor * cg.currentWeaponInfo->sprintMove[1];
            target[2] = factor * cg.currentWeaponInfo->sprintMove[2];
        } else if (cg.predictedPlayerEntity.currentState.eFlags & CG_WEAPON_STANCE_PRONE) {
            target[0] = factor * cg.currentWeaponInfo->proneMove[0];
            target[1] = factor * cg.currentWeaponInfo->proneMove[1];
            target[2] = factor * cg.currentWeaponInfo->proneMove[2];
        } else if (cg.predictedPlayerEntity.currentState.eFlags & CG_WEAPON_STANCE_CROUCH) {
            target[0] = factor * cg.currentWeaponInfo->duckedMove[0];
            target[1] = factor * cg.currentWeaponInfo->duckedMove[1];
            target[2] = factor * cg.currentWeaponInfo->duckedMove[2];
        } else {
            target[0] = factor * cg.currentWeaponInfo->standMove[0];
            target[1] = factor * cg.currentWeaponInfo->standMove[1];
            target[2] = factor * cg.currentWeaponInfo->standMove[2];
        }
        target[0] += cg_gun_move_f.value * factor;
        target[1] += cg_gun_move_r.value * factor;
        target[2] += cg_gun_move_u.value * factor;
    } else {
        target[0] = target[1] = target[2] = 0.0f;
    }

    if (cg.predictedPlayerState.viewHeightTarget == cg.predictedPlayerState.crouchViewHeight) {
        target[0] += cg.currentWeaponInfo->duckedOffset[0];
        target[1] += cg.currentWeaponInfo->duckedOffset[1];
        target[2] += cg.currentWeaponInfo->duckedOffset[2];
        target[0] += cg_gun_ofs_f.value;
        target[1] += cg_gun_ofs_r.value;
        target[2] += cg_gun_ofs_u.value;
    } else if (cg.predictedPlayerState.viewHeightTarget == cg.predictedPlayerState.proneViewHeight) {
        target[0] += cg.currentWeaponInfo->proneOffset[0];
        target[1] += cg.currentWeaponInfo->proneOffset[1];
        target[2] += cg.currentWeaponInfo->proneOffset[2];
        target[0] += cg_gun_ofs_f.value;
        target[1] += cg_gun_ofs_r.value;
        target[2] += cg_gun_ofs_u.value;
    }

    wp = &cg.weaponPosition;
    for (i = 0; i < 3; i++) {
        float frameTime;
        float step;
        float minStep;

        if (wp->weaponMoveAngles[i] == target[i]) {
            continue;
        }
        if (cg.predictedPlayerState.viewHeightCurrent == cg.predictedPlayerState.proneViewHeight) {
            frameTime = (float)cg.frametime;
            step = (cg_gun_move_rate.value + cg.currentWeaponInfo->moveSmoothProne)
                   * (target[i] - wp->weaponMoveAngles[i]) * frameTime * 0.001f;
        } else {
            frameTime = (float)cg.frametime;
            step = (cg_gun_move_rate.value + cg.currentWeaponInfo->moveSmooth)
                   * (target[i] - wp->weaponMoveAngles[i]) * frameTime * 0.001f;
        }
        if (wp->weaponMoveAngles[i] < target[i]) {
            minStep = frameTime * 0.001f * 0.1f;
            if (step < minStep) {
                step = minStep;
            }
            wp->weaponMoveAngles[i] += step;
            if (wp->weaponMoveAngles[i] > target[i]) {
                wp->weaponMoveAngles[i] = target[i];
            }
        } else {
            minStep = frameTime * 0.001f * -0.1f;
            if (step > minStep) {
                step = minStep;
            }
            wp->weaponMoveAngles[i] += step;
            if (wp->weaponMoveAngles[i] < target[i]) {
                wp->weaponMoveAngles[i] = target[i];
            }
        }
    }

    if (cg.predictedPlayerState.adsFraction != 0.0f) {
        if (cg.predictedPlayerState.adsFraction < 0.5f) {
            factor = 1.0f - cg.predictedPlayerState.adsFraction * 2.0f;
            angles[0] += wp->weaponMoveAngles[0] * factor;
            angles[1] += wp->weaponMoveAngles[1] * factor;
            angles[2] += wp->weaponMoveAngles[2] * factor;
        }
    } else {
        angles[0] += wp->weaponMoveAngles[0];
        angles[1] += wp->weaponMoveAngles[1];
        angles[2] += wp->weaponMoveAngles[2];
    }
}
