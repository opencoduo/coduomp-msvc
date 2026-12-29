#include "../globals.h"
#include "../client_recovered.h"

// Source: uo_cgame_mp_x86.dll 0x3001a980..0x3001aafe
//
// CG_DrawDamageDirectionIndicators — draw the fading damage-direction arrows
// around the crosshair (the directional companion of CG_DrawFlashDamage
// 0x3001a8e0). Each live cg.damageDirIndicators[] slot fades from 2x to 0 over
// its duration (clamped to 1) and is drawn through CG_DrawRotatedQuadPic,
// rotated by vectoyaw(viewaxis[0]) - slot yaw. Inside a scope the arrows are
// centred on the projected damage direction (cg_hudDamageIconInScope).

#define CG_DAMAGEDIR_CENTER_X 320.0f
#define CG_DAMAGEDIR_CENTER_Y 240.0f

/* Source: uo_cgame_mp_x86.dll 0x30071854 (.rdata) — cg_damageDirShaderParams, the
 * static rotated-quad shader/texcoord param block for the damage-direction HUD arrow
 * (floats {1,1,0,1,0,0,1,0} verified via objdump -s -j .rdata). Consumed by
 * CG_DrawDamageDirectionIndicators (0x3001aad5 PUSHes its address). Supersedes the mechanical
 * single-dword export g_const_float_one_30071854 (which saw only the leading 1.0f). */
const float cg_damageDirShaderParams[8] = {
    1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f
};
void CG_DrawDamageDirectionIndicators(void)
{
    vec4_t color = { 1.0f, 1.0f, 1.0f, 0.0f };
    float y;
    float x;
    float corners[8];
    float halfWidth;
    int i;
    int elapsed;
    int duration;
    float yaw;
    float alpha;

    if (!cg.snap) {
        return;
    }

    /* 0x3001a9b2: the overlay fraction is not used; retail passes the slot it
     * shares with yaw (and x), so the dummy output is written to yaw. */
    if (CG_GetWeapReticleZoom(&yaw)) {
        if (!cg_hudDamageIconInScope.integer) {
            return;
        }
        CG_CalcCrosshairPosition(&x, &y);
        x += CG_DAMAGEDIR_CENTER_X;
        y += CG_DAMAGEDIR_CENTER_Y;
    } else {
        x = CG_DAMAGEDIR_CENTER_X;
        y = CG_DAMAGEDIR_CENTER_Y;
    }

    halfWidth = cg_hudDamageIconWidth.value * 0.5f;
    corners[0] = corners[6] = -halfWidth;
    corners[2] = corners[4] = halfWidth;
    corners[1] = corners[3] = cg_hudDamageIconOffset.value;
    corners[5] = corners[7] = cg_hudDamageIconHeight.value + cg_hudDamageIconOffset.value;

    for (i = 0; i < CG_DAMAGE_DIRECTION_SLOT_COUNT; i++) {
        duration = cg.damageDirIndicators[i].duration;
        elapsed = cg.time - cg.damageDirIndicators[i].serverTime;
        if (elapsed <= 0 || elapsed >= duration) {
            continue;
        }
        yaw = vectoyaw(cg.refdef.viewaxis[0]) - cg.damageDirIndicators[i].yaw;
        alpha = 2.0f - (elapsed * 2.0f) / duration;
        if (1.0f < alpha) {
            color[3] = 1.0f;
        } else {
            color[3] = alpha;
        }
        trap_R_SetColor(color);
        CG_DrawRotatedQuadPic(corners, x, y, cg_damageDirShaderParams, yaw, cgs.media.hitDirectionShader);
    }
}


