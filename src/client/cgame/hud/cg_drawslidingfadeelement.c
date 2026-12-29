#include <stddef.h>  /* NULL */
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawGameMessages (0x3001af10)
 *
 * Emits cgame trap 0x1a at x = 6 and a y that follows the compass size:
 * 345 - (cg_hudCompassSize - 1) * 160 + 12, with mode 2. While the scoreboard
 * is showing, the HUD alpha is scaled by the alpha of
 * CG_FadeColor(cg.scoreFadeTime, 100), and nothing is drawn once that fade
 * has expired. Same shape as CG_DrawBoldGameMessages (0x3001afd0): the
 * coordinates go through the inlined Script_RoundToNearestInt (0x3000e810) and
 * the trap wrapper (0x3003d6d0) is inlined.
 */

/* trap 0x1a's trailing mode/count argument; role only, exact meaning unproven. */
#define CG_SLIDING_FADE_DRAW_MODE 2

void CG_DrawGameMessages(void)
{
    float x = 6.0f;
    float y = 345.0f - (cg_hudCompassSize.value - 1.0f) * 160.0f + 12.0f;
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
    trap_DrawNotifyLines(Script_RoundToNearestInt(x), Script_RoundToNearestInt(y), alpha,
                                CG_SLIDING_FADE_DRAW_MODE);
}
