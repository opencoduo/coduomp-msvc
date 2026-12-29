/* CG_FreeMarkPoly: retail cgame cg_marks (split from math_pool_helpers.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_FreeMarkPoly(markPoly_t *mark) /* 0x3002e450 */
{
    if (mark->prevMark == 0)
        CG_Error("CG_FreeLocalEntity: not active");

    mark->prevMark->nextMark = mark->nextMark;
    mark->nextMark->prevMark = mark->prevMark;
    mark->nextMark = cg_freeMarkPolys;
    cg_freeMarkPolys = mark;
}
