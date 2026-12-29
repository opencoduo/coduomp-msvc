// Source: uo_cgame_mp_x86.dll at the RVAs noted below.
// Evidence: corresponding records.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>
#include <string.h>

/* 0x3002a4e0: retail copies first and tests the pointer only before the
 * print (strncpy 0x3ff, terminator at +0x3ff, then text && *text), and passes
 * the va result as CG_Printf's format. */
void CG_LoadingString(const char *text) /* 0x3002a4e0 */
{
    Q_strncpyz(cg.infoScreenText, text, sizeof(cg.infoScreenText));
    
    if (text && text[0]) {
        CG_Printf(va("LOADING... %s\n", text));
    }
    trap_UpdateScreen();
}
