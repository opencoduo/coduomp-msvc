/* CG_SetSelectedPlayerName: retail cgame cg_newdraw (split from cgame_service_callbacks.c). */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "client/cgame/client_recovered.h"
#include "reference_client_crt.h"
#include "client/cgame/globals.h"

void CG_SetSelectedPlayerName(void) /* 0x3002ea90 */
{
    if (cg_currentSelectedPlayer.integer >= 0 && cg_currentSelectedPlayer.integer < cg_hudEmitCount)
        trap_Cvar_Set("cg_selectedPlayer", va("%d", cg_hudEmitClientTable[cg_currentSelectedPlayer.integer]));
}

int CG_GetSelectedPlayer(void) /* 0x3002ead0 */
{
    if (cg_currentSelectedPlayer.integer < 0 || cg_currentSelectedPlayer.integer >= cg_hudEmitCount) {
        cg_currentSelectedPlayer.integer = 0;
    }
    return cg_currentSelectedPlayer.integer;
}

void CG_SelectNextPlayer(void) /* 0x3002eaf0 */
{
    if (cg_currentSelectedPlayer.integer < 0 || cg_currentSelectedPlayer.integer >= cg_hudEmitCount) {
        cg_currentSelectedPlayer.integer = 0;
    } else {
        cg_currentSelectedPlayer.integer++;
    }
    CG_SetSelectedPlayerName();
}

void CG_SelectPrevPlayer(void) /* 0x3002eb40 */
{
    int32_t selected = cg_currentSelectedPlayer.integer;
    const int32_t count = cg_hudEmitCount;

    if (selected > 0 && selected < count)
        selected = (int32_t)((uint32_t)selected - 1u);
    else
        selected = count;

    cg_currentSelectedPlayer.integer = selected;
    if (selected >= 0 && selected < count)
        trap_Cvar_Set("cg_selectedPlayer", va("%d", cg_hudEmitClientTable[selected]));
}
