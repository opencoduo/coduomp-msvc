// Source: uo_cgame_mp_x86.dll 0x3003ffc0..0x300402a7
//
// CG_GetViewFov (0x3003ffc0) — compute the current view field of view (degrees) and,
// as a side effect, maintain the FOV/zoom transition trackers and the cgs.scrFade
// animator. The value is returned on the x87 stack (a float return).
//
// That is REJECTED here — this function parses nothing and touches no weapon-info
// field-parse table. It is pure x87 FOV/zoom math over the cgame view globals
// (cg_fov.value, cg.predictedPlayerState.pmType, cg.predictedPlayerState.{adsFraction, currentWeapon,
// vehicleType, vehiclePosition, entityStateFlags}, cg.currentWeaponInfo). The FOV
// clamp signature (base FOV forced to 90 in game mode 5, clamped to [80,160]) plus
// the float FOV return matches the cgame_mp.dll PPC symbol CG_GetViewFov; adopted as a
// provisional (behavior-based, NOT size-based) name.
//
// Callers observed: 0x300402b0 and 0x30042085, both consuming the returned float
// immediately as a view FOV (screen-projection / trig). Neither passes a real
// argument (the `push esi` at the first call site is a caller-saved register).
//
// The two stack locals reserved by `sub esp,8` are:
//   fov       (E-8) : the working FOV / return value
//   adsFrac   (E-4) : a snapshot of cg.predictedPlayerState.adsFraction
//
// This function reads cg.frametime (0x304831ac): the current frame's elapsed time
// in ms; here it is the staleness-window width for the per-ADS-slot FOV update
// (resolved from the cgame time-cluster consumers; see globals.h).
//
// Unresolved symbols left address-shaped (referenced but not proven from this one
// function's evidence, so not renamed here):
//   cgs.timeoutEndTime (0x30447fd0): the "timeout HUD end time (ms)"; a
//     prior worker proved the timeout role but kept the address suffix pending full
//     adjudication. Used here only as a `== 0` gate ("no HUD timeout active").

#include <float.h>
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>

#define FOV_DEFAULT_GAMEMODE5 90.0f /* 0x42b40000, forced FOV in cg.predictedPlayerState.pmType == 5 */
#define FOV_CLAMP_MIN         80.0f /* 0x42a00000 (0x3007bfb0), low clamp */
#define FOV_CLAMP_MAX        160.0f /* 0x43200000 (0x3007be90), high clamp */
#define FOV_VEHICLE_ADS       70.0f /* 0x428c0000 (0x3007bf84), vehicle-ADS lerp target */
#define FOV_ZOOM_SCOPE        55.0f /* 0x425c0000 (0x3007c004), returned for the zoom/scope pair */

/* cg.predictedPlayerState.vehiclePosition values the FOV path distinguishes (1/2/3).
 * Exact source enum name unresolved; named by proven role in this function. */
enum {
    VEHICLE_POSITION_DRIVER   = 1, /* the position that runs the ADS-blend FOV lerp */
    VEHICLE_POSITION_GUNNER   = 2, /* suppresses the ADS-blend lerp */
    VEHICLE_POSITION_PASSENGER = 3 /* diverts to the non-vehicle FOV path */
};

enum {
    FOV_FADE_BACKDATE_MS   = 10,  /* startTime = cg.time - 10 for the "just changed" fade */
    FOV_FADE_QUICK_MS      = 1,   /* 1 ms duration for the snap-in fade */
    FOV_FADE_STALE_MS      = 50,  /* transition is "stale" once older than cg.time - 50 (0x32) */
    FOV_FADE_SETTLE_MS     = 700  /* 0x2bc, settle-out fade duration */
};

/* RTCW CG_Fade (0x3001ab50, cg_startfovfade.c). */
void CG_Fade(int r, int g, int b, int a, int time, int duration);

float CG_GetViewFov(void)
{
    float adsFrac;
    float fov;
    float t;

    /* The Mac CG_GetViewFov body keeps only adsFraction in a local and reads
     * cg.time, the entity flags and the vehicle position from their fields. */
    adsFrac = cg.predictedPlayerState.adsFraction;

    if (cg.predictedPlayerState.pmType == PM_TYPE_INTERMISSION) {
        fov = FOV_DEFAULT_GAMEMODE5;
    } else {
        fov = cg_fov.value;
        if (fov < FOV_CLAMP_MIN) {
            fov = FOV_CLAMP_MIN;
        } else if (fov > FOV_CLAMP_MAX) {
            fov = FOV_CLAMP_MAX;
        }

        if ((cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE) &&
            !BG_AllowPlayerWeaponAtVehiclePos(cg.predictedPlayerState.vehicleType, cg.predictedPlayerState.vehiclePosition)) {
            int32_t adsIndex = (adsFrac == 0.0f) ? 0 : 1;

            if (BG_IsAimDownSightWeapon(cg.predictedPlayerState.currentWeapon) &&
                cg.predictedPlayerState.vehiclePosition != VEHICLE_POSITION_GUNNER) {
                if (cg.predictedPlayerState.vehiclePosition == VEHICLE_POSITION_DRIVER) {
                    fov = fov - (fov - FOV_VEHICLE_ADS) * adsFrac;
                }
            }

            if (cg.predictedPlayerState.vehiclePosition == VEHICLE_POSITION_DRIVER &&
                (cg_fovAdsUpdateTime[adsIndex] > cg.time ||
                 cg_fovAdsUpdateTime[adsIndex] < cg.time - cg.frametime)) {
                if (!cgs.timeoutEndTime) {
                    CG_Fade(0, 0, 0, 255, cg.time - FOV_FADE_BACKDATE_MS, FOV_FADE_QUICK_MS);
                }
                cg_fovTransitionTime = cg.time;
            } else {
                if (cg_fovLastVehiclePosition != cg.predictedPlayerState.vehiclePosition) {
                    CG_Fade(0, 0, 0, 255, cg.time - FOV_FADE_BACKDATE_MS, FOV_FADE_QUICK_MS);
                    cg_fovTransitionTime = cg.time;
                }
                cg_fovLastVehiclePosition = cg.predictedPlayerState.vehiclePosition;
            }
            /* One store after the join, as the Mac body writes it; it sets
             * retail's ESI/EDI assignment and shrink-wrapped saves. */
            cg_fovAdsUpdateTime[adsIndex] = cg.time;
        } else if (BG_IsAimDownSightWeapon(cg.predictedPlayerState.currentWeapon)) {
            if (adsFrac == 1.0f) {
                fov = cg.currentWeaponInfo->adsZoomFov;
            } else if (adsFrac != 0.0f) {
                if (cg.weaponPosition.adsZoomingIn) {
                    t = adsFrac - (1.0f - cg.currentWeaponInfo->adsZoomInFrac);
                    if (t > 0.0f) {
                        t /= cg.currentWeaponInfo->adsZoomInFrac;
                    }
                } else {
                    t = adsFrac - (1.0f - cg.currentWeaponInfo->adsZoomOutFrac);
                    if (t > 0.0f) {
                        t /= cg.currentWeaponInfo->adsZoomOutFrac;
                    }
                }
                if (t > 0.0f) {
                    fov = fov - (fov - cg.currentWeaponInfo->adsZoomFov) * t;
                }
            }
        }
    }

    if (!(cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE)) {
        if (cg_fovLastVehiclePosition > 0) {
            CG_Fade(0, 0, 0, 255, cg.time - FOV_FADE_BACKDATE_MS, FOV_FADE_QUICK_MS);
            cg_fovTransitionTime = cg.time;
        }
        cg_fovLastVehiclePosition = 0;
    }

    if (cg_fovTransitionTime > 0 && cg_fovTransitionTime < cg.time - FOV_FADE_STALE_MS) {
        CG_Fade(0, 0, 0, 0, cg.time - 1, FOV_FADE_SETTLE_MS);
        cg_fovTransitionTime = -1;
    }

    if (cg.predictedPlayerState.entityStateFlags & EF_ZOOM_FOV_MASK) {
        return FOV_ZOOM_SCOPE;
    }
    return fov;
}
