// Source: uo_cgame_mp_x86.dll 0x3001fda0..0x3001fde2

#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include <stdint.h>

DObjSkelMat *CG_DObjGetLocalTagMatrix(struct DObj_s *self, const char *tagName,
                                        centity_t *part)
{
    /* 3001fda5: EDI = trap(0xb2, self, tagName) -> the named DObj bone/tag index. */
    int32_t boneHandle = (int32_t)((uint32_t)trap_DObjGetBoneIndex(self, tagName));
    DObjSkelMat *boneMatrixTable;

    /* 3001fdb6: JGE keeps handle >= 0; a negative handle means no such tag / no
     * DObj -> return NULL. */
    if (boneHandle < 0) {
        return NULL;
    }

    /* 3001fdc3: calculate this bone hierarchy and run the entity controllers.
     * The helper takes self in ESI, the bone index in EDI, and the owning entity
     * as its stack argument. */
    CG_DObjCalcBone(self, part, boneHandle);

    /* 3001fdc9: EAX = trap(0xa0, self, 0) -> base of the per-bone matrix table;
     * 3001fdd7/3001fddd: index it by handle*0x40 (SHL 6) to select this bone's
     * 64-byte (4x4 float) matrix. No NULL guard in the machine code. */
    boneMatrixTable = trap_DObjGetMatrixArray(self);

    return &boneMatrixTable[boneHandle];
}
