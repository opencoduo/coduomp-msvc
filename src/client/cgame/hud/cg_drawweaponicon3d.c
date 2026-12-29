#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x30019ba0..0x30019ced
//
// CG_DrawTurretCrossHair — Q3 CG_DrawCrosshair shape: draw the view-locked
// entity's weapon reticle-centre shader, square reticleCenterSize scaled to
// real-screen pixels and centred in cg.refdef, with alpha
// cg_crosshairAlpha (skipped below 0.01). The zero x/y offsets still pass
// through the inlined UnresolvedFunction_3001c4c0 multiply.

void CG_DrawTurretCrossHair(void)
{
    vec4_t color = { 1.0f, 1.0f, 1.0f, 0.0f };
    centity_t *cent;
    int weapon;
    const weaponInfo_t *weap;
    float x;
    float y;
    float w;
    float h;

    if (!cg_drawCrosshair.integer) {
        return;
    }
    if (cg_paused.integer) {
        return;
    }
    if (cg.renderingThirdPerson) {
        return;
    }

    cent = &cg_entities[cg.predictedPlayerState.viewLockedEntityNum];
    if (!cent->currentState.weapon) {
        return;
    }
    weapon = cent->currentState.weapon;
    weap = BG_GetInfoForWeapon(weapon);
    if (!weap->reticleCenter[0]) {
        return;
    }

    color[3] = cg_crosshairAlpha.value;
    if (color[3] < 0.01f) {
        return;
    }
    trap_R_SetColor(color);

    x = 0.0f;
    y = 0.0f;
    w = weap->reticleCenterSize;
    h = weap->reticleCenterSize;
    CG_AdjustFrom640(&x, &y, &w, &h);
    trap_R_DrawStretchPic((cg.refdef.width - w) * 0.5f + x + cg.refdef.x,
                          (cg.refdef.height - h) * 0.5f + y + cg.refdef.y, w, h,
                          0.0f, 0.0f, 1.0f, 1.0f, cg_weapons[weapon].reticleCenterShader);
}
