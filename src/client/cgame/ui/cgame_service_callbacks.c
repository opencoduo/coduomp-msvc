// Source: uo_cgame_mp_x86.dll display/cinematic and HUD-selection callbacks.
// Evidence: corresponding records.

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "client/cgame/client_recovered.h"
#include "reference_client_crt.h"
#include "client/cgame/globals.h"

float CG_Cvar_Get(const char *cvar) /* 0x3002d530 */
{
    char buff[128];

    memset(buff, 0, sizeof(buff));
    trap_Cvar_VariableStringBuffer(cvar, buff, sizeof(buff));
    /* 0x3002d56f CALL atof; the binary64 result returns in ST0 unnarrowed.
     * Callers compare it against binary32 constants (PC_String_Parse 0x506a0). */
    return atof(buff);
}

int CG_OwnerDrawWidth(int ownerDraw, int font, float scale) /* 0x3002d590 */
{
    enum {
        CG_GAME_TYPE = 39,
        CG_KILLER = 50
    };

    switch (ownerDraw) {
    case CG_GAME_TYPE:
        return trap_R_Text_Width(CG_GameTypeString(), font, scale, 0);
    case CG_KILLER:
        return trap_R_Text_Width(CG_GetKillerText(), font, scale, 0);
    }
    return 0;
}

int CG_PlayCinematic(const char *name, float x, float y, float w, float h) /* 0x3002d610 */
{
    enum { CIN_loop = 2 };

    return trap_CIN_PlayCinematic(name, (int)x, (int)y, (int)w, (int)h, CIN_loop);
}

void CG_StopCinematic(int32_t handle) /* 0x3002d650 */
{
    trap_CIN_StopCinematic(handle);
}

void CG_DrawCinematic(int handle, float x, float y, float w, float h) /* 0x3002d670 */
{
    trap_CIN_SetExtents(handle, (int)x, (int)y, (int)w, (int)h);
    trap_CIN_DrawCinematic(handle);
}

void CG_RunCinematicFrame(int32_t handle) /* 0x3002d6c0 */
{
    trap_CIN_RunCinematic(handle);
}
