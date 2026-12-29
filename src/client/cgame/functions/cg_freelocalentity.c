/* CG_FreeLocalEntity: retail cgame cg_localents (split from recovered_medium_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>
#include <string.h>

void CG_FreeLocalEntity(localEntity_t *le) /* 0x3002aa30 */
{
    if (!le->prev) {
        CG_Error("CG_FreeLocalEntity: not active");
    }

    cg_numLocalEntities--;

    // remove from the doubly linked active list
    le->prev->next = le->next;
    le->next->prev = le->prev;

    // the free list is only singly linked
    le->next = cg_freeLocalEntities;
    cg_freeLocalEntities = le;
}
