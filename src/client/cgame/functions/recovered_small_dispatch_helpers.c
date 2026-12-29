// Source: uo_cgame_mp_x86.dll at the RVAs noted below.
// Evidence: corresponding records.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>
#include <string.h>

void CG_UpdateCvars(void) /* 0x3002b260 */
{
    int i;
    cvarTable_t *cv;

    for (i = 0, cv = cg_cvarTable; i < CG_CVAR_TABLE_COUNT; i++, cv++) {
        trap_Cvar_Update(cv->vmCvar);
    }
}
