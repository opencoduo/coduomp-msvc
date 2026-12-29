#include "bg_weapon.h"

#include "bg_pmove.h"

#include <stdint.h>


enum {
    BG_VIEWHEIGHT_LERP_LONG_MSEC = 400,
    BG_VIEWHEIGHT_LERP_SHORT_MSEC = 200
};

/*
 * The Windows cgame and game bodies are instruction-identical apart from
 * relocated globals and constants:
 *
 *   uo_cgame_mp_x86.dll 0x30011950
 *   uo_game_mp_x86.dll  0x20011890
 *
 * Both retain the active transition fraction and final interpolation in x87
 * ST0 under the process PC=53 policy.  The caller may therefore consume more
 * than binary32 precision even though each settled-stance return is a loaded
 * float. Period float expressions preserve that original live-ST0 contract;
 * there is no binary32 store at the active-transition return boundary.
 *
 * Linux game RVA 0x00032902 makes the same stance decisions but stores the
 * fraction and every interpolated result as binary32 before returning.  Its
 * public body consequently retains the original float return boundary.
 */

float BG_GetMinSpreadForWeapon(const playerState_t *ps, int32_t weapon, int32_t time, int32_t isAds)
{
    const weaponInfo_t *weaponInfo = BG_GetInfoForWeapon(weapon);
    int32_t fromViewHeight = ps->viewHeightLerpTarget;

    if (fromViewHeight != ps->viewHeightCurrent && ps->viewHeightLerpTime != 0) {
        int32_t duration;
        float fraction;

        duration = PM_GetViewHeightLerpTime(ps, fromViewHeight, ps->viewHeightLerpDown);

        fraction = (float)(time - ps->viewHeightLerpTime) / duration;
        if (fraction < 0.0f) {
            fraction = 0.0f;
        } else if (fraction > 1.0f) {
            fraction = 1.0f;
        }

        if (!isAds) {
            if (fromViewHeight == ps->proneViewHeight) {
                return fraction * (weaponInfo->hipSpreadProne - weaponInfo->hipSpreadDucked) + weaponInfo->hipSpreadDucked;
            }
            if (fromViewHeight == ps->standViewHeight) {
                return fraction * (weaponInfo->hipSpreadStandMin - weaponInfo->hipSpreadDucked) + weaponInfo->hipSpreadDucked;
            }
            if (ps->viewHeightLerpDown != 0) {
                return fraction * (weaponInfo->hipSpreadDucked - weaponInfo->hipSpreadStandMin) + weaponInfo->hipSpreadStandMin;
            }
            return fraction * (weaponInfo->hipSpreadDucked - weaponInfo->hipSpreadProne) + weaponInfo->hipSpreadProne;
        }
        if (fromViewHeight == ps->proneViewHeight) {
            return fraction * (weaponInfo->adsSpreadProne - weaponInfo->adsSpreadDucked) + weaponInfo->adsSpreadDucked;
        }
        if (fromViewHeight == ps->standViewHeight) {
            return fraction * (weaponInfo->adsSpread - weaponInfo->adsSpreadDucked) + weaponInfo->adsSpreadDucked;
        }
        if (ps->viewHeightLerpDown != 0) {
            return fraction * (weaponInfo->adsSpreadDucked - weaponInfo->adsSpread) + weaponInfo->adsSpread;
        }
        return fraction * (weaponInfo->adsSpreadDucked - weaponInfo->adsSpreadProne) + weaponInfo->adsSpreadProne;
    }

    if (!isAds) {
        if ((ps->playerStateFlags & PMF_PRONE) != 0) {
            return weaponInfo->hipSpreadProne;
        }
        if ((ps->playerStateFlags & PMF_DUCKED) != 0) {
            return weaponInfo->hipSpreadDucked;
        }
        return weaponInfo->hipSpreadStandMin;
    }
    if ((ps->playerStateFlags & PMF_PRONE) != 0) {
        return weaponInfo->adsSpreadProne;
    }
    if ((ps->playerStateFlags & PMF_DUCKED) != 0) {
        return weaponInfo->adsSpreadDucked;
    }
    return weaponInfo->adsSpread;
}
