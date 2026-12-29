#include "../client_recovered.h"

// Source: uo_cgame_mp_x86.dll 0x300451a0..0x30045225
//
// CG_CalculateWeaponPosition_SaveOffsetMovement — compute the aim-down-sight (ADS) view-relative offset
// for a world point `pos`, storing the result into the cgame global vec3
// cg.adsViewOffset, or zeroing it when ADS is not active.
// Name is role-derived from the ADS gating; exact original source
// name unproven.
//
// Register-argument ABI: `pos` (the world point to project) arrives in ECX
// (caller-set), no stack args, plain `RET`. Modeled here as a single vec3
// pointer parameter; no calling-convention attribute is added because the
// syntax-only build does not require one.

void CG_CalculateWeaponPosition_SaveOffsetMovement(const vec3_t pos)
{
    float adsFraction;

    /* BG_IsAimDownSightWeapon as the Mac caller (inlined, same code);
     * the call puts CG_CalculateWeaponPosition in retail's LTCG pass. */
    if (BG_IsAimDownSightWeapon(cg.predictedPlayerState.currentWeapon)) {
        /* 0x300451c6 FUCOMPP / TEST AH,0x44 / JNP: an equality test, so a
         * negative or NaN fraction also takes the offset path. */
        adsFraction = cg.predictedPlayerState.adsFraction;
        if (adsFraction != 0.0f) {
            cg.adsViewOffset[0] = (pos[0] - cg.refdef.vieworg[0]) * adsFraction;
            cg.adsViewOffset[1] = (pos[1] - cg.refdef.vieworg[1]) * adsFraction;
            cg.adsViewOffset[2] = (pos[2] - cg.refdef.vieworg[2]) * adsFraction;
            return;
        }
    }

    cg.adsViewOffset[0] = 0.0f;
    cg.adsViewOffset[1] = 0.0f;
    cg.adsViewOffset[2] = 0.0f;
}
