#include <stddef.h>  /* NULL */
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawBoldGameMessages (0x3001afd0)
 *
 * Emits cgame trap 0x1b at the fixed screen position (320, 150) with mode 3.
 * While the scoreboard is showing, the HUD alpha is scaled by the alpha of
 * CG_FadeColor(cg.scoreFadeTime, 100), and nothing is drawn once that fade
 * has expired. The coordinates go through the inlined
 * Script_RoundToNearestInt (0x3000e810); the trap wrapper (0x3003d700) is
 * inlined. Single caller: the CG_Draw2D tail dispatcher (0x3001c0d5).
 */

/* trap 0x1b's trailing mode/count argument; role only, exact meaning unproven. */
#define CG_SCOREBOARD_FADE_DRAW_MODE 3

void CG_DrawBoldGameMessages(void)
{
    float x = 320.0f;
    float y = 150.0f;
    float alpha;
    const float *color;

    if (cg.showScores) {
        color = CG_FadeColor(cg.scoreFadeTime, CG_FADE_TIME);
        if (!color) {
            return;
        }
        alpha = cg_hudAlpha.value * color[3];
    } else {
        alpha = cg_hudAlpha.value;
    }
    trap_DrawBoldMessages(Script_RoundToNearestInt(x), Script_RoundToNearestInt(y), alpha,
                                   CG_SCOREBOARD_FADE_DRAW_MODE);
}
