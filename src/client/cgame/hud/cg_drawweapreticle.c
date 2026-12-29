// Source: uo_cgame_mp_x86.dll 0x300195e0..0x30019b9f
//
// CG_DrawWeapReticle - draw the current weapon's ADS overlay and its selected
// overlay-reticle style. The overlay fraction becomes the white draw color's
// alpha and the function returns its complement for the ordinary crosshair.
// Name is corroborated by the same-module PPC symbol bank. StuckInClient is a
// rejected server-side size match.

#include "client/cgame/client_recovered.h"

enum weaponOverlayReticle_e {
    WEAPON_OVERLAY_RETICLE_NONE = 0,
    WEAPON_OVERLAY_RETICLE_CROSSHAIR = 1,
    WEAPON_OVERLAY_RETICLE_FG42 = 2,
    WEAPON_OVERLAY_RETICLE_SPRINGFIELD = 3,
    WEAPON_OVERLAY_RETICLE_GEWEHR43 = 4
};


/* Retail returns binary32 in ST0 (FLD DWORD 1.0 at 0x30019610). */
float CG_DrawWeapReticle(void)
{
    int weaponIndex;
    float overlayFrac;
    float x;
    float y;
    float width;
    float height;
    float centerX;
    float centerY;
    float left;
    float top;
    float right;
    float bottom;
    float halfWidth;
    float halfHeight;
    qhandle_t shader;
    float lineWidth;
    float lineOffset;
    float lineY;
    int reticle;
    vec4_t color = { 1.0f, 1.0f, 1.0f, 1.0f };

    if (!CG_GetWeapReticleZoom(&overlayFrac))
        return 1.0f;

    color[3] = overlayFrac;
    weaponIndex = BG_GetWeaponForInfo(cg.currentWeaponInfo);
    CG_CalcCrosshairPosition(&x, &y);

    /* Mac CG_DrawWeapReticle scales the crosshair position and overlay size
     * through CG_AdjustFrom640; LTCG inlines it. */
    centerX = x;
    centerY = y;
    width = cg.currentWeaponInfo->adsOverlayWidth;
    height = cg.currentWeaponInfo->adsOverlayHeight;
    CG_AdjustFrom640(&centerX, &centerY, &width, &height);
    centerX = centerX + cg.refdef.width * 0.5f + cg.refdef.x;
    centerY = centerY + cg.refdef.height * 0.5f + cg.refdef.y;
    trap_R_SetColor(color);

    if (cg.currentWeaponInfo->adsOverlayShader[0]) {
        /* Named half sizes: retail finishes left/top between the overlay
         * draw's pushes (0x300196e4..0x30019718). */
        halfWidth = width * 0.5f;
        left = centerX - halfWidth;
        halfHeight = height * 0.5f;
        top = centerY - halfHeight;
        shader = cg_weapons[weaponIndex].adsOverlayShader;
        trap_R_DrawStretchPic(left, top, width, height, 0, 0, 1, 1, shader);
        if (left > 0)
            trap_R_DrawStretchPic(0, 0, left, cg.refdef.height, 0, 0, 0, 1, shader);
        right = left + width;
        if (right < cg.refdef.width)
            trap_R_DrawStretchPic(right, 0, cg.refdef.width - right, cg.refdef.height, 0, 0, 0, 1, shader);
        if (top > 0)
            trap_R_DrawStretchPic(left, 0, width, top, 0, 0, 1, 0, shader);
        bottom = top + height;
        if (bottom < cg.refdef.height)
            trap_R_DrawStretchPic(left, bottom, width, cg.refdef.height - bottom, 0, 0, 1, 0, shader);
    }

    reticle = cg.currentWeaponInfo->adsOverlayReticle;
    if (reticle == WEAPON_OVERLAY_RETICLE_NONE) {
    } else if (reticle == WEAPON_OVERLAY_RETICLE_CROSSHAIR) {
        /* 0x3001983e: h starts as a copy of w (FLD ST0), then each is scaled. */
        float w = cg.currentWeaponInfo->reticleCenterSize;
        float h = w;
        w *= cgs.screenXScale;
        h *= cgs.screenYScale;
        trap_R_DrawStretchPic((cg.refdef.width - w) * 0.5f + cgs.screenXScale * x + cg.refdef.x,
                              (cg.refdef.height - h) * 0.5f + cgs.screenYScale * y + cg.refdef.y,
                              w, h, 0, 0, 1, 1, cg_weapons[weaponIndex].reticleCenterShader);
    } else if (reticle == WEAPON_OVERLAY_RETICLE_FG42) {
        color[0] = color[1] = color[2] = 0;
        trap_R_SetColor(color);
        trap_R_DrawStretchPic(centerX - 1, centerY, 3, height * 0.9f, 0, 0, 1, 1, cgs.media.hudSoftLineShader);
        lineWidth = width * 0.75f;
        lineY = centerY - 1;
        trap_R_DrawStretchPic(centerX - width * 0.9f, lineY, lineWidth, 3, 0, 0, 1, 1, cgs.media.hudSoftLineHShader);
        /* The offset is a named temporary: retail adds centerX after the
         * constant pushes (0x30019b71). */
        lineOffset = width * 0.15f;
        trap_R_DrawStretchPic(centerX + lineOffset, lineY, lineWidth, 3, 0, 0, 1, 1, cgs.media.hudSoftLineHShader);
    } else if (reticle == WEAPON_OVERLAY_RETICLE_SPRINGFIELD) {
        color[0] = color[1] = color[2] = 0;
        trap_R_SetColor(color);
        trap_R_DrawStretchPic(centerX - 1, centerY - height * 0.9f, 3, height * 1.8f, 0, 0, 1, 1, cgs.media.hudSoftLineShader);
        trap_R_DrawStretchPic(centerX - width * 0.9f, centerY - 1, width * 1.8f, 3, 0, 0, 1, 1, cgs.media.hudSoftLineHShader);
    } else if (reticle == WEAPON_OVERLAY_RETICLE_GEWEHR43) {
        color[0] = color[1] = color[2] = 0;
        trap_R_SetColor(color);
        trap_R_DrawStretchPic(centerX - 1, centerY, 3, height * 0.9f, 0, 0, 1, 1, cgs.media.hudSoftLineShader);
        lineWidth = width * 0.75f;
        lineY = centerY - 1;
        trap_R_DrawStretchPic(centerX - width * 0.9f, lineY, lineWidth, 3, 0, 0, 1, 1, cgs.media.hudSoftLineHShader);
        lineOffset = width * 0.15f;
        trap_R_DrawStretchPic(centerX + lineOffset, lineY, lineWidth, 3, 0, 0, 1, 1, cgs.media.hudSoftLineHShader);
    }

    trap_R_SetColor(NULL);
    return 1.0f - overlayFrac;
}
