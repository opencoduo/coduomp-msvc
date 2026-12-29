#include "../client_recovered.h"
#include "../globals.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Source: uo_cgame_mp_x86.dll 0x3003f430..0x3003f505
//
// The Mac CG_FxTest has the same two Com_Printf and two CG_Argv calls plus the
// filename copy, resolving the command handler's source name.
//
// Retail copies the name with strncpy (0x5be00) and terminates element 63
// itself; the interval is atof's double times the binary64 1000.0 (0x7bd08)
// converted by _ftol2.

void CG_FxTest(void)
{
    int effect;

    if (trap_Argc() < 2) {
        Com_Printf("Must supply filename from base path.  Optional restart time.\n");
    }

    Q_strncpyz(cg.periodicEffectName, CG_Argv(1), sizeof(cg.periodicEffectName));
    

    effect = trap_FX_RegisterEffect(cg.periodicEffectName);
    Com_Printf("Spawning Fx %s with ID: %d\n", cg.periodicEffectName, effect);
    trap_FX_PlaySimpleEffectID(effect, cg.periodicEffectOrigin);
    cg.periodicEffectLastTime = cg.time;

    if (trap_Argc() == 3) {
        cg.periodicEffectInterval = atof(CG_Argv(2)) * 1000.0;
    } else {
        cg.periodicEffectInterval = 0;
    }
}
