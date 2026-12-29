#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x3003f400..0x3003f424

void CG_FxRestart(void)
{
    Com_Printf("FX Restarting so off-line changes are loaded.\n");
    trap_FX_FreeSystem();
    trap_FX_InitSystem();
}
