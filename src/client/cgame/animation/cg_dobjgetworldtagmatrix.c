// Source: uo_cgame_mp_x86.dll 0x3001fdf0..0x3001feba

#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include <stdint.h>
#include "math/vector_macros.h"

/*
 * CG_DObjGetWorldTagMatrix — build the world-space
 * bone/tag matrix for a client entity's DObj skeleton and write it into `out`.
 * It resolves a DObj bone handle, advances the entity's
 * DObj trace-part state, fetches the engine bone-matrix table, builds a local
 * orientation matrix from the entity's angles+origin via AngleVectors, and
 * composes the two into a world matrix. It is the composing sibling of the lighter
 * 0x3001fda0, which shares the exact prologue and DObj-handle logic but returns
 * the raw bone-matrix pointer instead of a composed world matrix.
 *
 * ABI (register-argument, proven from the machine code and the 0x3001fda0
 * sibling): `self` (the DObj context object) arrives in ECX (MOV ESI,ECX at
 * 0x3001fdf8, reused for both cgame syscalls). `tagName` (the named bone/tag to
 * resolve, e.g. "tag_flash") arrives in EAX: the prologue `PUSH EAX` at 0x3001fdf7
 * is NOT saved-register scratch — it is the second argument to trap(0xb2, self,
 * tagName) (PUSH EAX / PUSH ESI / PUSH 0xb2 / CALL / ADD ESP,0xc). `entity` is the
 * first STACK arg ([ESP+0x50] after the prologue) — a centity_t* whose origin
 * (+0x208) and axis angles (+0x214) feed the local matrix. `out` is the second
 * stack arg ([ESP+0x54]) — the float[16] world matrix the composer writes. Returns
 * qboolean in EAX: 1 on success, 0 when the entity has no DObj (negative handle) or
 * a NULL bone-matrix pointer. Callee cleans its own stack (SUB/ADD ESP,0x3c).
 * Because the convention is register-based it is modeled with ordered parameters
 * and no calling-convention attribute (syntax-only build does not require one).
 * (tagName was omitted by the earlier reconstruction, which mislabeled the EAX
 * push as scratch; the two-arg trap(0xb2) shape and the "tag_flash"/weaponName
 * strings loaded into EAX at every call site prove it is the tag-name argument.)
 *
 * Per-instruction proof of every behavior-affecting statement:
 *   3001fdfa PUSH EAX(tagName) / PUSH ESI / PUSH 0xb2 / CALL [cgame_syscall]
 *                                                       EDI = trap(0xb2,self,tagName)
 *   3001fe0b TEST EDI,EDI ; JL 0x3001fe33                 handle < 0 -> return 0
 *   3001fe0f MOV EBX,[ESP+0x50]                            EBX = entity (arg0)
 *   3001fe13 PUSH EBX / CALL 0x30022080                   CG_DObjCalcBone
 *                                                          (ESI=self, EDI=handle,
 *                                                           stack arg = entity)
 *   3001fe19 PUSH 0 / PUSH ESI / PUSH 0xa0 / CALL [syscall] EBP = trap(0xa0,self,0)
 *   3001fe29 SHL EDI,0x6 ; ADD EBP,EDI                     EBP = table + (handle<<6)
 *   3001fe31 JNZ 0x3001fe3d                                EBP == 0 -> return 0
 *                (JNZ tests EBP after ADD; the fall-through at 0x3001fe33 returns 0)
 *   3001fe3d LEA EDX,[EBX+0x214]                           angles = &entity.axisAngles
 *   3001fe43 LEA EBX,[ESP+0x34] (up) / EDI,[ESP+0x10] (right) / ESI,[ESP+0x1c] (fwd)
 *   3001fe4f CALL 0x3004a200                               AngleVectors(angles,
 *                                                           fwd,right,up)
 *   3001fe54 FLD 0.0f ; FSUB [ESP+0x10] ; FSTP [ESP+0x28]  local.row1[0] = -right[0]
 *   3001fe5e MOV EAX,[ESP+0x50] ; load [EAX+0x208/20c/210] = entity.origin
 *   3001fe74 (store negated right) ; ...
 *   3001fe78 FLD 0.0f ; FSUB [ESP+0x14] ; FSTP [ESP+0x2c]  local.row1[1] = -right[1]
 *   3001fe7e MOV [ESP+0x40]=origin[0] / [ESP+0x44]=origin[1] / [ESP+0x48]=origin[2]
 *   3001fe8a MOV EDX,[ESP+0x54]                            EDX = out (arg1)
 *   3001fe96 MOV EAX,ESI (=&local matrix) ; MOV ECX,EBP (=bone matrix)
 *   3001fe98 FLD 0.0f ; FSUB [ESP+0x18] ; FSTP [ESP+0x30]  local.row1[2] = -right[2]
 *   3001fea8 CALL 0x3004ab30                               CG_ComposeBoneMatrix(
 *                                                           bone, &local, out)
 *   3001feb0 MOV EAX,1 ; RET                                return qtrue
 *
 * The stack local at [ESP+0x1c..+0x4b] is one contiguous matrix43_t built as:
 *   row0 (+0x1c) = forward   (AngleVectors forward output)
 *   row1 (+0x28) = -right    (0.0f - AngleVectors right, component-wise)
 *   row2 (+0x34) = up        (AngleVectors up output)
 *   row3 (+0x40) = origin    (entity.lerpOrigin at +0x208, a plain dword copy)
 * The 0.0f subtrahend is the shared .rdata constant at 0x3007bcec; the plain
 * dword copies of the origin carry the float bit patterns through unchanged.
 * The Mac CG_DObjGetWorldTagMatrix follows the corresponding local-tag lookup,
 * AnglesToAxis, and matrix-composition path, resolving the source name.
 */
/* Parameter order follows the Mac body (cent r3, obj r4, tagName r5, out r6).
 * Callers then evaluate a call-computed tag name before pushing the entity, as
 * retail does at CG_CalcVehicleViewPos 0x300409c8, 0x30040dca and 0x300411de.
 * LTCG inlines CG_DObjGetLocalTagMatrix (0x1fda0), so its NULL result test
 * becomes the post-add EBP test, and AnglesToAxis (0x4c200, /Op unit), which
 * keeps the 0.0f - right subtraction. */
qboolean CG_DObjGetWorldTagMatrix(centity_t *entity, struct DObj_s *self, const char *tagName, DObjSkelMat *out)
{
    DObjSkelMat *boneMatrix;
    matrix43_t local;

    boneMatrix = CG_DObjGetLocalTagMatrix(self, tagName, entity);
    if (!boneMatrix) {
        return qfalse;
    }

    AnglesToAxis(entity->lerpAngles, local.axis);
    VectorCopy(entity->lerpOrigin, local.origin);
    DObjSkel2MatrixMultiply43(boneMatrix, &local, out);
    return qtrue;
}
