// Source: uo_cgame_mp_x86.dll 0x3001fec0..0x3001ffcd

#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "math/vector_macros.h"

/*
 * CG_DObjGetViewModelTagMatrix (provisional-by-role) — resolve a named DObj
 * bone/tag on `self`, advance that bone's DObj trace-part state, then compose the
 * fixed placement `cg.specialTagPlacement` into the bone's engine matrix to produce
 * a world-space tag matrix in `out`. Returns qtrue on success, qfalse when the
 * entity has no such tag.
 * It is the third sibling of the DObj bone-world-matrix family
 * alongside CG_DObjGetWorldTagMatrix (0x3001fdf0) and the lighter 0x3001fda0.
 * All three resolve a bone index via trap 0xb2, index the per-bone matrix table via
 * trap 0xa0 (base + handle<<6), and (for the composing variants) compose a local
 * placement matrix into that bone matrix via CG_ComposeBoneMatrix. This variant
 * differs in two proven ways:
 *   - its local placement is the FIXED global cg.specialTagPlacement (an
 *     orientation_t at 0x3048b0e4), not a per-entity angles-derived matrix;
 *   - between resolving the bone and reading the matrix table it inlines the four
 *     DObj bone-calculation traps (CreateSkelForBone 0xab, GetHierarchyBits 0xad,
 *     CalcAnim 0x9a, CalcSkel 0xae) rather than calling CG_DObjCalcBone, and it
 *     issues no controller call. It also omits the
 *     NULL bone-matrix guard the 0x3001fdf0 sibling has.
 *
 * ABI (register-argument, proven from the machine code and the sibling producers):
 *   - `self` (the DObj context object) arrives in EDI; it is the first argument to
 *     every cgame trap here (0xb2/0xab/0xad/0x9a/0xae/0xa0).
 *   - `tagName` arrives in EAX; it is the second argument to the bone-index trap
 *     0xb2 (trap(0xb2, self, tagName)).
 *   - `out` (a full 4x4 float world matrix) is the sole incoming stack argument
 *     ([base+0x4]); it is the composer's EDX destination at the end.
 * Returns qboolean in EAX (1 success / 0 no-tag). The prologue PUSH ESI/EAX/EDI is
 * a mixed save+arg frame: ESI is a saved register (POP ESI in the epilogue), while
 * the pushed EAX and EDI double as the first two stack args of the initial 0xb2
 * trap. Callee cleans its own stack (SUB/ADD ESP,0x40, plus the RET). Because the
 * convention is register-based it is modeled with ordered parameters and no
 * calling-convention attribute (syntax-only build does not require one).
 *
 * Per-instruction proof of every behavior-affecting statement:
 *   3001fec6 PUSH 0xb2 (over pushed EDI,EAX) / CALL [cgame_syscall]
 *                                         ESI = trap(0xb2, self=EDI, tagName=EAX)
 *   3001fed6 TEST ESI,ESI ; JGE           ESI < 0 (JGE not taken) -> return 0
 *   3001fee3 PUSH ESI/EDI/0xab / CALL      trap(0xab, self, boneHandle) begin
 *   3001fef1 TEST EAX,EAX ; JNZ 0x3001ff2c nonzero begin -> skip fetch/prep/flush
 *   3001fefc PUSH &part/ESI/EDI/0xad       trap(0xad, self, boneHandle, &part) fetch
 *   3001ff0d PUSH &part/EDI/0x9a           trap(0x9a, self, &part) prep
 *   3001ff1e PUSH &part/EDI/0xae           trap(0xae, self, &part) flush
 *   3001ff2f PUSH 0/EDI/0xa0 / CALL        ECX = trap(0xa0, self, 0) matrix table
 *   3001ff3a..ffb1 build local matrix from cg.specialTagPlacement (12 dwords):
 *                  local.axis[0..2] <- cg.specialTagPlacement.axis (0x3048b0f0..)
 *                  local.origin    <- cg.specialTagPlacement.origin (0x3048b0e4..)
 *   3001ffa6 SHL ESI,6 ; 3001ffb8 ADD ECX,ESI  ECX = table + (boneHandle<<6)
 *   3001ffad MOV EDX,[ESP+0x54] (=[base+4])     EDX = out (incoming stack arg)
 *   3001ffba LEA EAX,[ESP+0x14]                 EAX = &local
 *   3001ffbe CALL 0x3004ab30                    CG_ComposeBoneMatrix(bone,&local,out)
 *   3001ffc3 MOV EAX,1 ; ... ; RET              return qtrue
 *
 * The 16-byte `partBits` local (base-0x40) is the four-word DObj hierarchy bitset:
 * 0xad fills it, 0x9a consumes it for animation, and 0xae consumes it for the
 * final skeleton. The local matrix (base-0x30) is adjacent and non-overlapping.
 */
qboolean CG_DObjGetViewModelTagMatrix(struct DObj_s *self,
                                         const char *tagName,
                                         DObjSkelMat *out)
{
    int boneIndex;
    uint32_t partBits[4];
    DObjSkelMat *boneMatrix;
    matrix43_t local;

    boneIndex = trap_DObjGetBoneIndex(self, tagName);
    if (boneIndex < 0) {
        return qfalse;
    }

    if (!trap_DObjCreateSkelForBone(self, boneIndex)) {
        trap_DObjGetHierarchyBits(self, boneIndex, partBits);
        trap_DObjCalcAnim(self, partBits);
        trap_DObjCalcSkel(self, partBits);
    }

    boneMatrix = trap_DObjGetMatrixArray(self) + boneIndex;
    AxisCopy(cg.specialTagPlacement.axis, local.axis);
    VectorCopy(cg.specialTagPlacement.origin, local.origin);
    DObjSkel2MatrixMultiply43(boneMatrix, &local, out);
    return qtrue;
}
