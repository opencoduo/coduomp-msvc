// Source: uo_cgame_mp_x86.dll 0x3002ea30..0x3002ea73
// Quake 3 CG_SetPrintString shape: routes a print into the system-chat or
// team-chat lines read by the CG_DrawArea*Chat owner draws. No caller in the
// retail image references it (retained body). The
// three bytes at 0x3002ea3d are a side-effect-free loop-alignment NOP.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <string.h>

/* 0x3002ea20: an empty retained body where Quake 3 cg_newdraw.c has
 * CG_InitTeamChat, just before CG_SetPrintString. No retail caller. */
void CG_InitTeamChat(void)
{
}

void RouteHudString(int32_t type, const char *text)
{
    /* Type 0 (ECX) writes the system-chat line; any other type shifts the
     * team-chat line down one slot first. strcpy is the inline intrinsic. */
    if (type == 0) {
        strcpy(cg_trapStringBuffer1, text);
    } else {
        strcpy(cg_trapStringB, cg_hudEmitScratchBuffer);
        strcpy(cg_hudEmitScratchBuffer, text);
    }
}

/* 0x3002ea80: an empty retained body where Quake 3 cg_newdraw.c has
 * CG_CheckOrderPending, just after CG_SetPrintString. No retail caller. */
void CG_CheckOrderPending(void)
{
}
