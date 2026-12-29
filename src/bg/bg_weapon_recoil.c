#include "bg_weapon.h"

#include "reference_crt.h"

#include <stdint.h>


/*
 * The Windows cgame and game bodies are instruction-identical apart from
 * relocations to their weapon table, rand routine, and constants:
 *
 *   uo_cgame_mp_x86.dll  0x30016120..0x300162e5
 *   uo_game_mp_x86.dll   0x20016060..0x20016225
 *
 * Both receive playerState_t, recoil velocity, and view kick in EAX, EBX, and
 * EDI respectively.  The Linux game body at RVA 0x000396bc uses the same
 * source-level argument order through its ordinary stack ABI.  Its first
 * pointer is named gclient_t in game code, but playerState_t is its zero-offset
 * prefix and is the only portion this function reads.
 *
 * The behavioral split is genuine.  Windows rand has a 15-bit result and its
 * optimized body retains selected max-min/sample expressions in x87 before
 * their final stores.  Linux rand has a 31-bit result and the unoptimized body
 * spills each range delta and completed random result to binary32. The random
 * quotient remains live through multiplication and addition before that store.
 */


#define BG_RECOIL_RANDOM_DIVISOR 32768.0f

void BG_WeaponFireRecoil(playerState_t *ps, vec2_t recoilVelocity,
                         vec3_t viewKick)
{
    const weaponInfo_t *weaponInfo = BG_GetInfoForWeapon(ps->currentWeapon);
    float pitch;
    float yaw;
    const float adsFraction = ps->adsFraction;

    if (adsFraction == 1.0f) {
        pitch = weaponInfo->fireViewkickAdsPitchMin + (weaponInfo->fireViewkickAdsPitchMax - weaponInfo->fireViewkickAdsPitchMin) * ((float)rand() / BG_RECOIL_RANDOM_DIVISOR);
        yaw = weaponInfo->fireViewkickAdsYawMin + (weaponInfo->fireViewkickAdsYawMax - weaponInfo->fireViewkickAdsYawMin) * ((float)rand() / BG_RECOIL_RANDOM_DIVISOR);
    } else {
        pitch = weaponInfo->fireViewkickHipPitchMin + (weaponInfo->fireViewkickHipPitchMax - weaponInfo->fireViewkickHipPitchMin) * ((float)rand() / BG_RECOIL_RANDOM_DIVISOR);
        yaw = weaponInfo->fireViewkickHipYawMin + (weaponInfo->fireViewkickHipYawMax - weaponInfo->fireViewkickHipYawMin) * ((float)rand() / BG_RECOIL_RANDOM_DIVISOR);
    }

    viewKick[0] = -pitch;
    viewKick[1] = yaw;
    viewKick[2] = viewKick[1] * -0.5f;

    if (adsFraction > 0.0f) {
        pitch = weaponInfo->fireRecoilAdsPitchMin + (weaponInfo->fireRecoilAdsPitchMax - weaponInfo->fireRecoilAdsPitchMin) * ((float)rand() / BG_RECOIL_RANDOM_DIVISOR);
        yaw = (float)rand() / BG_RECOIL_RANDOM_DIVISOR;
        yaw *= (weaponInfo->fireRecoilAdsYawMax - weaponInfo->fireRecoilAdsYawMin);
        yaw += weaponInfo->fireRecoilAdsYawMin;
    } else {
        pitch = weaponInfo->fireRecoilHipPitchMin + (weaponInfo->fireRecoilHipPitchMax - weaponInfo->fireRecoilHipPitchMin) * ((float)rand() / BG_RECOIL_RANDOM_DIVISOR);
        yaw = (float)rand() / BG_RECOIL_RANDOM_DIVISOR;
        yaw *= (weaponInfo->fireRecoilHipYawMax - weaponInfo->fireRecoilHipYawMin);
        yaw += weaponInfo->fireRecoilHipYawMin;
    }

    recoilVelocity[0] += pitch;
    recoilVelocity[1] += yaw;
}
