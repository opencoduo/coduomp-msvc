#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawSubtitles (0x3001b0f0)
 *
 * When cg_subtitles is set, emits cgame trap 0x1d at the fixed screen position
 * (135, 425) with the HUD alpha and mode 2. The coordinates go through the
 * inlined Script_RoundToNearestInt (0x3000e810); the trap wrapper (0x3003d750)
 * is inlined. Single caller: the CG_Draw2D tail dispatcher.
 */

/* trap 0x1d's trailing mode/count argument; role only, exact meaning unproven. */
#define CG_FIXED_FADE_DRAW_MODE 2

void CG_DrawSubtitles(void)
{
    float x;
    float y;

    if (!cg_subtitles.integer) {
        return;
    }
    x = 135.0f;
    y = 425.0f;
    trap_DrawSubtitles(Script_RoundToNearestInt(x), Script_RoundToNearestInt(y), cg_hudAlpha.value,
                              CG_FIXED_FADE_DRAW_MODE);
}
