#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawMiniConsole (0x3001b070)
 *
 * Emits cgame trap 0x1c at the fixed screen position (2, 4) with the HUD alpha.
 * Gate: never when con_minicon is negative; when it is zero, only in developer
 * mode. The coordinates go through the inlined Script_RoundToNearestInt
 * (0x3000e810); the trap wrapper (0x3003d730) is inlined. Retail keeps the
 * alpha in its own stack slot, stored between the two coordinates. Single
 * caller: the CG_Draw2D tail dispatcher.
 */

void CG_DrawMiniConsole(void)
{
    float x;
    float y;
    float alpha;

    if (cg_minicon.integer < 0) {
        return;
    }
    if (!cg_developer.integer && !cg_minicon.integer) {
        return;
    }
    x = 2.0f;
    alpha = cg_hudAlpha.value;
    y = 4.0f;
    trap_DrawMiniConsole(Script_RoundToNearestInt(x), Script_RoundToNearestInt(y), alpha);
}
