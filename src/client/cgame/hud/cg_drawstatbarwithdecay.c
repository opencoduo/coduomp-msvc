#include "compat/coduo_layout.h"
#include "../client_recovered.h"
#include "../globals.h"
#include "reference_static_assert.h"

// Source: uo_cgame_mp_x86.dll 0x3002f9d0..0x3002fc9e
// CG_DrawPlayerBarHealth — health bar (health / max health) with a red trailing
// segment that holds, then decays toward the live value. Register ABI from the
// owner-draw caller 0x300324e3: color ESI, rect EDI, shader on the stack. The
// level clamp after the fraction clamp is retail's (0x3002fab6..0x3002faed).

REFERENCE_STATIC_ASSERT(cg_drawstatbarwithdecay_51, CODUO_ARRAY_OFFSET(snapshot_t, ps.stats, STAT_HEALTH) == 0x128); /* "snapshot health at +0x128" */
REFERENCE_STATIC_ASSERT(cg_drawstatbarwithdecay_53, CODUO_ARRAY_OFFSET(playerState_t, stats, STAT_MAX_HEALTH) == 0x124); /* "playerState maxHealth at +0x124" */
REFERENCE_STATIC_ASSERT(cg_drawstatbarwithdecay_55, offsetof(playerState_t, psClientNum) == 0xd4); /* "playerState client number at +0xd4" */

void CG_DrawPlayerBarHealth(float *color, const rectDef_t *rect, int32_t hShader)
{
    playerState_t *ps = &cg.snap->ps;
    float frac;
    float level;
    float x;
    float y;
    float w;
    float h;

    if (ps->stats[STAT_HEALTH] && ps->stats[STAT_MAX_HEALTH]) {
        frac = (float)ps->stats[STAT_HEALTH] / ps->stats[STAT_MAX_HEALTH];
        if (frac < 0.0f) {
            frac = 0.0f;
        } else if (frac > 1.0f) {
            frac = 1.0f;
        }
    } else {
        frac = 0.0f;
    }

    level = frac < 0.0f ? 0.0f : (frac > 1.0f ? 1.0f : frac);

    if (frac > 0.0f) {
        x = rect->x;
        y = rect->y;
        w = frac * rect->w;
        h = rect->h;
        CG_AdjustFrom640(&x, &y, &w, &h);
        if (level > 0.5f) {
            color[0] = (1.0f - level) * color[0] * 2;
            color[2] = (1.0f - level) * color[2] * 2;
        } else {
            color[1] = (level + 0.2f) * color[1] + 0.3f;
        }
        trap_R_SetColor(color);
        trap_R_DrawStretchPic(x, y, w, h, 0.0f, 0.0f, frac, 1.0f, hShader);
    }

    if (cg_statBarLastClientNum != ps->psClientNum) {
        cg_statBarLastClientNum = ps->psClientNum;
        cg_statBarDisplayFrac = frac;
        cg_statBarHoldTimer = cg_statBarHoldSeed;
    } else if (frac < cg_statBarDisplayFrac) {
        if (cg_statBarHoldTimer) {
            cg_statBarHoldTimer -= cg.frametime;
            if (cg_statBarHoldTimer < 0) {
                cg_statBarHoldTimer = 0;
            }
        } else {
            cg_statBarDisplayFrac -= cg.frametime * 0.0012f;
            if (cg_statBarDisplayFrac <= frac) {
                cg_statBarDisplayFrac = frac;
                cg_statBarHoldTimer = cg_statBarHoldSeed;
            }
        }
    } else {
        cg_statBarDisplayFrac = frac;
        cg_statBarHoldTimer = cg_statBarHoldSeed;
    }

    if (cg_statBarDisplayFrac > frac) {
        x = frac * rect->w + rect->x;
        y = rect->y;
        w = (cg_statBarDisplayFrac - frac) * rect->w;
        h = rect->h;
        CG_AdjustFrom640(&x, &y, &w, &h);
        color[0] = 1.0f;
        color[1] = 0.0f;
        color[2] = 0.0f;
        trap_R_SetColor(color);
        trap_R_DrawStretchPic(x, y, w, h, frac, 0.0f, cg_statBarDisplayFrac, 1.0f, hShader);
    }

    trap_R_SetColor(NULL);
}
