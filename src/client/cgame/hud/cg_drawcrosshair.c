// Source: uo_cgame_mp_x86.dll 0x30019cf0..0x3001a4c6
//
// CG_DrawCrosshair - per-frame crosshair for the local player: the 3D weapon
// icon while zoomed, the two fixed vehicle sights, then the ADS-shrunk centre
// reticle (with the grenade cook-off pulse) and four side pieces spread by the
// stance-blended weapon spread, each drawn as a 0/90-degree quad. Q3
// cg_draw.c CG_DrawCrosshair shape.

#include "../client_recovered.h"

enum {
    CROSSHAIR_VEHICLE_LARGE_SIGHT = 1,
    CROSSHAIR_VEHICLE_SMALL_SIGHT = 2,
    CROSSHAIR_PULSE_MSEC = 1000
};

#define CROSSHAIR_MIN_ALPHA 0.01f
#define CROSSHAIR_ADS_OVERLAY_GROWTH 1.5f
#define CROSSHAIR_PULSE_GROWTH 0.01f
#define CROSSHAIR_AIM_SPREAD_SCALE (1.0f / 255.0f)

void CG_DrawCrosshair(void)
{
    float adsFraction = cg.predictedPlayerState.adsFraction;
    float size;
    float sizeScale;
    vec4_t color = { 1.0f, 1.0f, 1.0f, 0.0f };
    float x;
    float y;
    float adsOffset;
    int weaponIndex;

    sizeScale = 1.0f;
    adsOffset = 0.0f;

    if (cg.renderingThirdPerson) {
        return;
    }

    color[3] = cg_crosshairAlpha.value;
    if (cg.predictedPlayerState.entityStateFlags & EF_ZOOM_FOV_MASK) {
        if (cg.predictedPlayerState.viewLockedEntityNum != ENTITYNUM_NONE) {
            CG_DrawTurretCrossHair();
        }
        return;
    }

    if ((cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE) && !(cg.predictedPlayerState.entityStateFlags & EF_VEHICLE_ALLOW_WEAPON)
        && !BG_AllowPlayerWeaponAtVehiclePos(cg.predictedPlayerState.vehicleType, cg.predictedPlayerState.vehiclePosition)) {
        color[0] = color[1] = color[2] = 0.0f;
        color[3] = 0.6f;
        if (cg.predictedPlayerState.vehiclePosition == CROSSHAIR_VEHICLE_LARGE_SIGHT) {
            if (cg.predictedPlayerState.vehicleType == cg.predictedPlayerState.vehiclePosition) {
                return;
            }
            CG_FillRect(300.0f, 240.0f, 40.0f, 2.0f, color);
            CG_FillRect(319.0f, 242.0f, 2.0f, 16.0f, color);
            return;
        }
        if (cg.predictedPlayerState.vehiclePosition == CROSSHAIR_VEHICLE_SMALL_SIGHT) {
            CG_FillRect(310.0f, 240.0f, 20.0f, 2.0f, color);
            CG_FillRect(319.0f, 242.0f, 2.0f, 8.0f, color);
        }
        return;
    }

    if (cg.predictedPlayerState.serverCursorHint == CURSOR_HINT_FRIENDLY) {
        color[0] = color[2] = 0.25f;
    }

    weaponIndex = BG_GetWeaponForInfo(cg.currentWeaponInfo);
    if (!weaponIndex) {
        return;
    }

    color[3] = CG_DrawWeapReticle() * cg_crosshairAlpha.value;
    if (color[3] < CROSSHAIR_MIN_ALPHA) {
        return;
    }
    if (!cg_drawCrosshair.integer) {
        return;
    }
    if (cg_paused.integer) {
        return;
    }
    if (adsFraction == 1.0f && cg_drawGun.integer) {
        return;
    }
    if (cg.predictedPlayerState.weaponState == WEAPON_STATE_MELEE_WINDUP || cg.predictedPlayerState.weaponState == WEAPON_STATE_MELEE_RELAX
        || cg.predictedPlayerState.weaponState == WEAPON_STATE_RELOADING || cg.predictedPlayerState.weaponState == WEAPON_STATE_RAISING
        || cg.predictedPlayerState.weaponState == WEAPON_STATE_DROPPING) {
        return;
    }

    CG_CalcCrosshairPosition(&x, &y);
    trap_R_SetColor(color);

    if (adsFraction != 0.0f) {
        float frac;

        if (cg.weaponPosition.adsZoomingIn) {
            frac = adsFraction - (1.0f - cg.currentWeaponInfo->adsCrosshairInFrac);
            if (frac > 0.0f) {
                frac /= cg.currentWeaponInfo->adsCrosshairInFrac;
            }
        } else {
            frac = adsFraction - (1.0f - cg.currentWeaponInfo->adsCrosshairOutFrac);
            if (frac > 0.0f) {
                frac /= cg.currentWeaponInfo->adsCrosshairOutFrac;
            }
        }
        if (frac > 0.0f) {
            sizeScale = 1.0f - 0.5f * frac;
            adsOffset = (float)(480.0f / cg.refdef.fov_y) * cg.currentWeaponInfo->adsPitchOffset * frac;
        }

        if (!cg_drawGun.integer) {
            if (sizeScale < 1.0f) {
                qhandle_t shader;

                shader = cg_weapons[weaponIndex].reticleCenterShader;
                if (!shader) {
                    shader = trap_R_RegisterShader(cg_crosshairNoGun.string, R_IMAGE_TRACK_HUD);
                }
                if (shader) {
                    float drawX;
                    float drawY;
                    float drawH;

                    /* Mac: CG_AdjustFrom640 with zero width/height placeholders. */
                    drawX = x;
                    drawY = y;
                    size = 0.0f;
                    drawH = 0.0f;
                    CG_AdjustFrom640(&drawX, &drawY, &size, &drawH);
                    /* Load, then scale: retail multiplies between the constant
                     * pushes (0x3001a03f). */
                    size = cg.currentWeaponInfo->reticleCenterSize;
                    size *= CROSSHAIR_ADS_OVERLAY_GROWTH - sizeScale;
                    trap_R_DrawStretchPic((cg.refdef.width - size) * 0.5f + drawX + cg.refdef.x,
                                          (cg.refdef.height - size) * 0.5f + drawY + cg.refdef.y,
                                          size, size, 0.0f, 0.0f, 1.0f, 1.0f, shader);
                }
            }
            if (adsFraction == 1.0f) {
                trap_R_SetColor(NULL);
                return;
            }
        }
    }

    if (!cg_crosshairDynamic.integer) {
        x = 0.0f;
        y = adsOffset;
    }

    if (cg.currentWeaponInfo->reticleCenter[0]) {
        float drawX;
        float drawY;
        float drawH;

        /* Mac: the reticle offset goes through CG_AdjustFrom640 with zero
         * width/height placeholders; the width slot then holds the size. */
        drawX = x;
        drawY = y;
        size = 0.0f;
        drawH = 0.0f;
        CG_AdjustFrom640(&drawX, &drawY, &size, &drawH);
        size = cg.currentWeaponInfo->reticleCenterSize;
        if (cg.currentWeaponInfo->weaponType == WEAPTYPE_GRENADE) {
            int grenadeTime;
            int seconds;

            grenadeTime = cg.predictedPlayerState.grenadeTimeLeft;
            if (grenadeTime && cg.currentWeaponInfo->specialTimeEnabled) {
                seconds = grenadeTime / CROSSHAIR_PULSE_MSEC;
                if (cg.grenadePulseLastSpecialTime % CROSSHAIR_PULSE_MSEC < grenadeTime % CROSSHAIR_PULSE_MSEC
                    && seconds < sizeof(cgs.media.soundGrenadePulse) / sizeof(cgs.media.soundGrenadePulse[0])) {
                    CG_PlayClientSoundAliasByName(cgs.media.soundGrenadePulse[seconds]);
                    grenadeTime = cg.predictedPlayerState.grenadeTimeLeft;
                }
                cg.grenadePulseLastSpecialTime = grenadeTime;
                size += grenadeTime % CROSSHAIR_PULSE_MSEC * CROSSHAIR_PULSE_GROWTH;
            }
        }
        size *= sizeScale;
        trap_R_DrawStretchPic((cg.refdef.width - size) * 0.5f + cg.refdef.x + drawX,
                              (cg.refdef.height - size) * 0.5f + cg.refdef.y + drawY,
                              size, size, 0.0f, 0.0f, 1.0f, 1.0f, cg_weapons[weaponIndex].reticleCenterShader);
    }

    if (cg.currentWeaponInfo->reticleSide[0]) {
        float frac;
        float spreadX;
        float spreadY;
        float minOfs;
        qhandle_t shader;
        int i;

        color[3] = CG_DrawWeapReticle() * (1.0f - cg.predictedPlayerState.aimSpreadScale * CROSSHAIR_AIM_SPREAD_SCALE) * cg_crosshairAlpha.value;
        if (color[3] < cg_crosshairAlphaMin.value) {
            color[3] = cg_crosshairAlphaMin.value;
        }
        trap_R_SetColor(color);

        frac = BG_GetMinSpreadForWeapon(&cg.predictedPlayerState, weaponIndex, cg.snap->serverTime, 0);
        frac = (frac + (cg.currentWeaponInfo->maxSpread - frac) * (cg.predictedPlayerState.aimSpreadScale * CROSSHAIR_AIM_SPREAD_SCALE)) * sizeScale;
        spreadX = (float)(640.0f / cg.refdef.fov_x) * frac;
        spreadY = (float)(480.0f / cg.refdef.fov_y) * frac;
        minOfs = cg.currentWeaponInfo->reticleMinOfs;
        if (spreadX < minOfs) {
            spreadX = minOfs;
        }
        if (spreadY < minOfs) {
            spreadY = minOfs;
        }

        shader = cg_weapons[weaponIndex].reticleSideShader;
        i = 0;
        {
            float align[4][2] = { { -0.5f, -1.0f }, { 0.0f, -0.5f }, { -0.5f, 0.0f }, { -1.0f, -0.5f } };
            float dir[4][2] = { { 0.0f, -1.0f }, { 1.0f, 0.0f }, { 0.0f, 1.0f }, { -1.0f, 0.0f } };
            float nudge[4][2] = { { 0.0f, -1.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { -1.0f, 0.0f } };

            for (; i < 4; i++) {
                float size;
                float drawX;
                float drawY;
                float drawH;

                /* Mac: CG_AdjustFrom640 with zero width/height placeholders. */
                drawX = spreadX * dir[i][0] + x;
                drawY = spreadY * dir[i][1] + y;
                size = 0.0f;
                drawH = 0.0f;
                CG_AdjustFrom640(&drawX, &drawY, &size, &drawH);
                size = cg.currentWeaponInfo->reticleSideSize * sizeScale;
                trap_R_DrawStretchPicRotate(drawX + size * align[i][0] + nudge[i][0] - (float)(size * dir[i][0]) * cg.currentWeaponInfo->hipReticleSidePos + cg.refdef.width * 0.5f + cg.refdef.x,
                                   drawY + size * align[i][1] + nudge[i][1] - (float)(size * dir[i][1]) * cg.currentWeaponInfo->hipReticleSidePos + cg.refdef.height * 0.5f + cg.refdef.y,
                                   size, size, 0.0f, (float)((i >> 1) & 1), 1.0f, (float)(((i - 2) >> 1) & 1), (float)(i & 1) * 90.0f, shader);
            }
        }
    }

    trap_R_SetColor(NULL);
}
