#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_GetWeapReticleZoom (0x30019520) — the ADS overlay fade fraction for the
 * current weapon: 0 unless it has an overlay shader or reticle and the ADS
 * fraction is nonzero; then the part of the ADS fraction past
 * (1 - adsZoomIn/OutFrac), scaled by that fraction when positive. Returns
 * whether the overlay is visible (above 0.01; NaN counts as visible, as the
 * retail compare does). `frac` arrives in ECX under LTCG.
 */

#define CG_ADS_OVERLAY_VISIBLE_FRAC 0.01f

qboolean CG_GetWeapReticleZoom(float *frac)
{
    float adsFraction = cg.predictedPlayerState.adsFraction;

    *frac = 0.0f;
    if (!cg.currentWeaponInfo->adsOverlayShader[0] && !cg.currentWeaponInfo->adsOverlayReticle) {
        return qfalse;
    }
    if (adsFraction == 0.0f) {
        return qfalse;
    }
    if (cg.weaponPosition.adsZoomingIn) {
        *frac = adsFraction - (1.0f - cg.currentWeaponInfo->adsZoomInFrac);
        if (*frac > 0.0f) {
            *frac /= cg.currentWeaponInfo->adsZoomInFrac;
        }
    } else {
        *frac = adsFraction - (1.0f - cg.currentWeaponInfo->adsZoomOutFrac);
        if (*frac > 0.0f) {
            *frac /= cg.currentWeaponInfo->adsZoomOutFrac;
        }
    }
    if (*frac <= CG_ADS_OVERLAY_VISIBLE_FRAC) {
        return qfalse;
    }
    return qtrue;
}
