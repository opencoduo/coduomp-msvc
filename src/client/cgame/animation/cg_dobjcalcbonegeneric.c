#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include <stdint.h>

// Source: uo_cgame_mp_x86.dll 0x300220e0..0x30022163
//
// CG_DObjCalcBoneGeneric — entity-index form of the one-bone DObj calculation.
// It acquires the DObj `self` handle itself via trap 0xa5 (with the
// i386 stack implicitly carrying the saved EDI/index as its argument)
// instead of receiving it, and the `part` it dispatches is an element of the
// per-index centity array at 0x3048c6e0 (centity_t, stride 0x288 = 648)
// whose leading fields are the entity state consumed by CG_DoControllers.
//
// ABI (proven from machine code): register-argument helper. EDI and EBX are
// consumed as incoming register values (neither is initialized in the body):
//   EDI = effect/client index, range-checked < 1024 (== MAX_GENTITIES)
//         before it selects the slot passed to the dispatcher (0x3002212c
//         CMP EDI,0x400; JGE skips-dispatch).
//   EBX = bone index forwarded to CreateSkelForBone/GetHierarchyBits.
// They are modeled here as explicit parameters `index` and `boneIndex`; the
// caller-observed register ABI is documented above (not expressible as plain cdecl
// without inline asm, so no attribute is added — see WORKFLOW RET-imm guidance).
// The exact name comes from the Mac cgame symbol.
void CG_DObjCalcBoneGeneric(int32_t index, int32_t boneIndex)
{
    uint32_t partBits[4];
    struct DObj_s *obj;

    obj = (struct DObj_s *)trap_GetDObj(index);
    if (trap_DObjCreateSkelForBone(obj, boneIndex)) {
        return;
    }
    trap_DObjGetHierarchyBits(obj, boneIndex, partBits);
    trap_DObjCalcAnim(obj, partBits);
    if (index < MAX_GENTITIES) {
        CG_DoControllers(&cg_entities[index], partBits);
    }
    trap_DObjCalcSkel(obj, partBits);
}
