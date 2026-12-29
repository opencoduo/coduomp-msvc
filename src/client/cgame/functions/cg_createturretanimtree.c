/* CG_GetAnimations: retail cgame cg_ents (split from recovered_tiny_routing_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <string.h>

XAnim *CG_GetAnimations(int32_t eType, int32_t entityNum) /* 0x30021e80 */
{
    uint32_t offsetBits;
    intptr_t displacement;
    centity_t *entity;
    if (eType != ET_TURRET) {
        return NULL;
    }
    /* 0x30021e8c IMUL and 0x30021e92 ADD are target-dword effective-address
     * arithmetic. Use the native element stride while retaining the wrapped
     * Win32 displacement and avoiding C array-bound assumptions. */
    offsetBits = (uint32_t)entityNum * (uint32_t)sizeof(cg_entities[0]);
    displacement = (intptr_t)(int32_t)offsetBits;
    entity = (centity_t *)(
        (uintptr_t)(void *)cg_entities + (uintptr_t)displacement);
    return CG_GetMG42Anims(entity);
}
