#include "../abi/ui_module_abi.h"
#include "ui_functions.h"
#include "ui_globals.h"

enum {
    UI_POSTGAME_ACTIVE_MENU = 6
};

// Source: uo_ui_mp_x86.dll 0x400089d0..0x40008a28
// Same-module PPC symbol: UI_ShowPostGame.
void UI_ShowPostGame(qboolean newHighScore)
{
    /* Retail (0x89d0) checks the /GS cookie with no live buffer: a declared,
     * unused char array (as cgame's CG_LoadHud_f). */
    char unusedBuffer[MAX_STRING_CHARS];

    trap_Cvar_Set("cg_thirdPerson", "0");
    trap_Cvar_Set("sv_killserver", "1");
    uiInfo.soundHighScore = newHighScore;
    if (menuCount > 0) {
        ui_activeMenu = UI_POSTGAME_ACTIVE_MENU;
    }
}
