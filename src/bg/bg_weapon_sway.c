// Source: uo_cgame_mp_x86.dll 0x30015ca0..0x30016112
//
// BG_CalculateWeaponPosition_Sway -- blend the active weapon's hip/ADS sway
// envelope, derive view-angle deltas from the saved previous view angles, and
// smoothly update the two sway-output carriers. The G_SetUICvars header name is
// rejected: this body reads player/weaponInfo_t data and performs angle math only.

#include "bg_weapon_position.h"
#include "bg_bob.h"
#include "bg_bob_binding.h"
#include "bg_vehicle.h"
#include "bg_weapon.h"
#include "math/q_math.h"

#include <math.h>
#include <stdint.h>

#define BG_SWAY_MILLISECONDS_TO_SECONDS 0.001f
/* The snap epsilon compared at 0x30015ee7 etc. is the QWORD at 0x3007be28 =
 * 0x3f50624de0000000, which is the FLOAT 0.001f widened to double storage --
 * NOT the double 0.001 (0x3f50624dd2f1a9fc). The f-suffixed literal promotes
 * to exactly that value in the double compares below. */
#define BG_SWAY_SNAP_EPSILON 0.001f
#define BG_SWAY_HALF_TURN 180.0f
#define BG_SWAY_FULL_TURN 360.0f

/*
 * The separately emitted smoothing body is present in both authoritative
 * targets (Windows cgame 0x30015c50; Linux game RVA 0x00039236).  Its source
 * argument order is target, current, rate, msec.  Windows returns the live
 * PC=53 x87 expression, whereas Linux explicitly reloads a binary32 result
 * before returning.  The Windows sway body below inlines the same source
 * operation instead of calling this function; Linux calls it four times.
 */
float BG_WeaponTrackValue(float target, float current, float rate,
                                     int32_t msec)
{
    float delta = target - current;
    float step = rate * delta * (msec * BG_SWAY_MILLISECONDS_TO_SECONDS);

    if (fabs((double)delta) > BG_SWAY_SNAP_EPSILON) {
        if (fabs((double)delta) < fabs((double)step)) {
            return target;
        }
        return current + step;
    }
    return target;
}

void BG_CalculateWeaponPosition_Sway(const playerState_t *ps,
                                     vec3_t previousViewAngles,
                                     vec3_t outPosition, vec2_t outAngles,
                                     float scale, int frameTime)
{
    const weaponInfo_t *weapon = BG_GetInfoForWeapon(ps->currentWeapon);
    float adsFraction = ps->adsFraction;
    float maxAngle;
    float lerpSpeed;
    float pitchScale;
    float yawScale;
    float horizontalScale;
    float verticalScale;
    vec3_t deltaAngles;
    vec3_t targetPosition;

    if (BG_IsAimDownSightWeapon(ps->currentWeapon)) {
        /* 0x30015cde TEST AH,0x41 / JNZ skips the gate check when
         * adsFraction < 0 OR == 0 (or unordered): the early return needs
         * adsFraction STRICTLY greater than zero. */
        if (adsFraction > 0.0f && weapon->adsOverlayReticle != 0) {
            return;
        }
        maxAngle = (weapon->adsSwayMaxAngle - weapon->swayMaxAngle) * adsFraction + weapon->swayMaxAngle;
        lerpSpeed = (weapon->adsSwayLerpSpeed - weapon->swayLerpSpeed) * adsFraction + weapon->swayLerpSpeed;
        pitchScale = (weapon->adsSwayPitchScale - weapon->swayPitchScale) * adsFraction + weapon->swayPitchScale;
        yawScale = (weapon->adsSwayYawScale - weapon->swayYawScale) * adsFraction + weapon->swayYawScale;
        horizontalScale = (weapon->adsSwayHorizScale - weapon->swayHorizScale) * adsFraction + weapon->swayHorizScale;
        verticalScale = (weapon->adsSwayVertScale - weapon->swayVertScale) * adsFraction + weapon->swayVertScale;
    } else {
        maxAngle = weapon->swayMaxAngle;
        lerpSpeed = weapon->swayLerpSpeed;
        pitchScale = weapon->swayPitchScale;
        yawScale = weapon->swayYawScale;
        horizontalScale = weapon->swayHorizScale;
        verticalScale = weapon->swayVertScale;
    }

    pitchScale *= scale;
    yawScale *= scale;
    horizontalScale *= scale;
    verticalScale *= scale;

    AnglesSubtract(ps->viewAngles, previousViewAngles, deltaAngles);

    /* Both deltas are clamped to +/-maxAngle. The negated bound is built by
     * the FLD at 0x30015e27, which executes while the four AngleSubtract args
     * are still pushed: [ESP+0x1c] there is frame slot +0xc, the maxAngle
     * blend (NOT the yawScale slot the raw displacement suggests). FCHS then
     * stores -maxAngle for both lower-bound FCOMs (0x30015e3c/0x30015e64). */
    if (deltaAngles[0] < -maxAngle) {
        deltaAngles[0] = -maxAngle;
    } else if (deltaAngles[0] > maxAngle) {
        deltaAngles[0] = maxAngle;
    }
    if (deltaAngles[1] < -maxAngle) {
        deltaAngles[1] = -maxAngle;
    } else if (deltaAngles[1] > maxAngle) {
        deltaAngles[1] = maxAngle;
    }

    targetPosition[1] = deltaAngles[1] * horizontalScale;
    targetPosition[2] = deltaAngles[0] * verticalScale;

    /* Snap-condition polarity at every carrier (0x30015eef/0x30015f00 etc.):
     * the step-add path requires |error| STRICTLY greater than the epsilon
     * (TEST AH,0x41/JNZ snaps on less-or-equal), and is taken when
     * |step| <= |error| OR the compare is unordered (TEST AH,0x41/JZ snaps
     * only on strictly-greater). The inlined smoothing helper supplies these tests. */
    outPosition[1] = BG_WeaponTrackValue(targetPosition[1], outPosition[1], lerpSpeed, frameTime);
    outPosition[2] = BG_WeaponTrackValue(targetPosition[2], outPosition[2], lerpSpeed, frameTime);

    deltaAngles[0] *= pitchScale;
    deltaAngles[1] *= yawScale;
    while (deltaAngles[0] - outAngles[0] > BG_SWAY_HALF_TURN) {
        deltaAngles[0] -= BG_SWAY_FULL_TURN;
    }
    while (deltaAngles[1] - outAngles[1] > BG_SWAY_HALF_TURN) {
        deltaAngles[1] -= BG_SWAY_FULL_TURN;
    }
    outAngles[0] = BG_WeaponTrackValue(deltaAngles[0], outAngles[0], lerpSpeed, frameTime);
    outAngles[1] = BG_WeaponTrackValue(deltaAngles[1], outAngles[1], lerpSpeed, frameTime);

    outAngles[0] = AngleNormalize180(outAngles[0]);
    outAngles[1] = AngleNormalize180(outAngles[1]);
    previousViewAngles[0] = ps->viewAngles[0];
    previousViewAngles[1] = ps->viewAngles[1];
    previousViewAngles[2] = ps->viewAngles[2];
}
