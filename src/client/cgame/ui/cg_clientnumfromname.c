/* CG_ClientNumFromName: retail cgame cg_newdraw (split from cgame_callbacks.c). */

#include <stdint.h>
#include <stddef.h>

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "reference_static_assert.h"

#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)

/* 0x300327f0: Q_stricmp inlines to the NULL tests and Q_stricmpn(.., 99999). */
int CG_ClientNumFromName(const char *p)
{
    int i;

    for (i = 0; i < cgs.maxclients; i++) {
        if (bgs.clientinfo[i].infoValid && Q_stricmp(bgs.clientinfo[i].name, p) == 0) {
            return i;
        }
    }
    return -1;
}
