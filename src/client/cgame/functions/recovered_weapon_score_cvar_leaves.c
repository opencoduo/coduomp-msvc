// Complete weapon-table, scoreboard, and view-size leaves recovered from the
// exact uo_cgame_mp_x86.dll instruction records named at each function.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_SizeUp_f(void) /* 0x30017270 */
{
    int32_t value =
        (int32_t)((uint32_t)cg_viewsize.integer + 10u);
    trap_Cvar_Set("cg_viewsize", va("%i", value));
}

void CG_SizeDown_f(void) /* 0x300172a0 */
{
    int32_t value =
        (int32_t)((uint32_t)cg_viewsize.integer - 10u);
    trap_Cvar_Set("cg_viewsize", va("%i", value));
}
