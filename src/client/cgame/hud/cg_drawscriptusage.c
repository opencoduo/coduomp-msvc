// Source: uo_cgame_mp_x86.dll 0x30017e90..0x30018017

#include "../client_recovered.h"
#include "../globals.h"

#include <stdint.h>

/*
 * CG_DrawScriptUsage (0x30017e90) — cg_drawScriptUsage overlay: three script-VM
 * counters (traps 0xd1/0xd2/0xd3) formatted with va() and drawn as unscaled
 * 8x16 white text lines. Each line is an inlined CG_DrawStringExt
 * (0x3001ce40) with adjustFlag set: its {1,1,1,1} default-color local is stored
 * before every trap even though colorWhite is passed, and y gains 16*0.8.
 */
#define CG_SCRIPTUSAGE_X       480.0f
#define CG_SCRIPTUSAGE_Y       80.0f
#define CG_SCRIPTUSAGE_LINE    16.0f
#define CG_SCRIPTUSAGE_CHAR_W  8.0f
#define CG_SCRIPTUSAGE_CHAR_H  16.0f

void CG_DrawScriptUsage(void)
{
    CG_DrawStringExt(colorWhite, 1, 1, CG_SCRIPTUSAGE_X, CG_SCRIPTUSAGE_Y,
                            (void *)va(cg_scriptNumVarsDebugFormat, trap_GetNumScriptVars()),
                            CG_SCRIPTUSAGE_CHAR_W, CG_SCRIPTUSAGE_CHAR_H, 0);
    CG_DrawStringExt(colorWhite, 1, 1, CG_SCRIPTUSAGE_X, CG_SCRIPTUSAGE_Y + CG_SCRIPTUSAGE_LINE,
                            (void *)va(cg_scriptNumThreadsDebugFormat, trap_GetNumScriptThreads()),
                            CG_SCRIPTUSAGE_CHAR_W, CG_SCRIPTUSAGE_CHAR_H, 0);
    CG_DrawStringExt(colorWhite, 1, 1, CG_SCRIPTUSAGE_X, CG_SCRIPTUSAGE_Y + 2 * CG_SCRIPTUSAGE_LINE,
                            (void *)va(cg_scriptStringUsageDebugFormat, trap_GetStringUsage()),
                            CG_SCRIPTUSAGE_CHAR_W, CG_SCRIPTUSAGE_CHAR_H, 0);
}
