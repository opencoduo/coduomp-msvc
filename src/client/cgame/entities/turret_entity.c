// Source: uo_cgame_mp_x86.dll 0x3001eca0..0x3001eda3
//
// CG_ProcessEntity's eType-11 render handler. This is the arm reached from the
// 16-entry eType jump table at 0x30022228 whose element 11 is 0x3002218d
// (`CALL 0x3001eca0; POP..; RET`), dispatched from 0x30022170 which does
// `MOV EBX,EAX; CALL 0x3001e7f0(=CG_EntityEffects); CMP [EBX+4],0xf; JA default;
// JMP [0x30022228 + eType*4]`. The default arm prints "Bad entity type: %i"
// (0x30077138). So the dispatched object is a centity (centity_t) passed in
// EBX, with eType at +4; this file handles eType == 11.
//
// It builds and submits an RT_MODEL render entity via
// trap_R_AddRefEntityToScene (trap 0x3d), exactly the CG_General / CG_Item
// family. Its precise CoD source name (CG_Mover / CG_Corona / etc. for eType 11)
// is not provable from this body alone — several eType handlers build a model
// entity — so the function keeps a role name here (CG_ProcessEntity eType-11 model
// handler) rather than an unproven guess. Same-module PPC bank lists CG_Mover,
// CG_Portal, CG_Beam, CG_Corona-family handlers; eType 11 is not pinned to one,
// so no server name is adopted.
//
// This function is a near-clone of CG_General (0x3001e430): identical /GS frame,
// identical EF_NODRAW gate, identical CG_PreProcess_GetDObj +
// CG_DOBJ_GET_HANDLE preamble, identical origin/oldorigin = lerpOrigin and
// AnglesToAxis(lerpAngles, axis). It DIFFERS in the render-entity
// head/tail it fills:
//   * CG_General sets reType(+0x00)=RT_MODEL and defers renderfx/lightingOrigin
//     to CG_LockLightingOrigin, storing handle@+0x90 / owner@+0x94.
//   * This handler writes an EXPLICIT head — renderfx(+0x04)=RF_LIGHTING_ORIGIN
//     and lightingOrigin(+0x0c) = {wA0, wA1, wA2 + 32.0f} — instead of calling
//     CG_LockLightingOrigin.
// The render entity is the ordinary refEntity_t. Its base is the pre-syscall
// `ESP+8` established by LEA at 0x3001ed0c and passed at 0x3001ed6b. The two
// syscall pushes at 0x3001ed6f/70 move ESP down by eight bytes before the final
// stores, so [ESP+0x10], [ESP+0xa0], and [ESP+0xa4] are respectively re+0x00,
// re+0x90, and re+0x94 — not re+0x08, re+0x98, and re+0x9c.
//
// Behavior proven from the bytes:
//   1. 0x3001eca0-ac / 0x3001ed91-a2: /GS frame — AND ESP,-8; SUB ESP,0xa8;
//      snapshot __security_cookie into the aligned frame; verify via
//      __security_check_cookie (0x30061639) on exit. Not source-level; omitted.
//   2. 0x3001ecb8: MOV AL,[EBX+8]; TEST AL,AL; JS -> low byte of cent->currentState.eFlags
//      has bit 7 set (EF_NODRAW = 0x80) -> skip everything and return.
//   3. 0x3001ecc5: CG_PreProcess_GetDObj(cent->currentState.eType,
//      cgs.gameModels[cent->currentState.modelIndex]) with ESI = cent->currentState.number
//      (register arg). Caller-cleaned (plain RET); its two pushed args' 8 bytes
//      are folded into the ADD ESP,0x10 after the following trap-0xa5 call.
//   4. 0x3001ece1: handle = cgame_syscall(CG_DOBJ_GET_HANDLE, cent->currentState.number)
//      (PUSH [EBX]; PUSH 0xa5; CALL [cgame_syscall]; ADD ESP,0x10). ESI = handle.
//      TEST ESI,ESI; JZ -> no DObj skeleton, nothing to draw; return.
//   5. 0x3001ecf9-0x3001ed66: build the on-stack render entity. REP STOSD zeroes
//      0x27 (39) dwords = 0x9c bytes (memset), then:
//        - renderfx      = RF_LIGHTING_ORIGIN (0x80)              [re+0x04]
//        - lightingOrigin = { wA[0], wA[1], wA[2] + 32.0f }        [re+0x0c]
//              (0x3001ecf9 FLD [ebx+0x208]; ...; 0x3001ed46 FADD [0x3007bdd0] =
//               +32.0f; the wA[2] copy is used for both lightingOrigin.z and
//               oldorigin.z/origin.z)
//        - axis          = AnglesToAxis(lerpAngles, &re.axis@+0x1c) [0x4c200],
//        - origin        = cent->lerpOrigin                      [re+0x44]
//        - oldorigin     = cent->lerpOrigin                      [re+0x54]
//   6. After the two syscall pushes, 0x3001ed72/0x3001ed79/0x3001ed80 store
//      dobj=handle [re+0x90], owner=cent [re+0x94], and
//      reType=RT_MODEL(1) [re+0x00].
//   7. 0x3001ed88: trap_R_AddRefEntityToScene(&re) (PUSH &re; PUSH 0x3d).
//
// The register-arg ABI (cent in EBX) and the /GS cookie save/verify are i386
// calling-convention details, recorded here and expressed as plain C per the
// contract.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include <string.h>
#include "math/vector_macros.h"


/* .rdata 0x3007bdd0 = 0x42000000 = 32.0f: added to lerpOrigin[2] to form the
 * lighting-origin Z used for this eType-11 model entity. */
#define CG_ET11_LIGHTING_Z_OFFSET 32.0f

void CG_mg42(centity_t *cent /* EBX */)
{
    refEntity_t ent;
    entityState_t *s1;
    struct DObj_s *dobj;

    s1 = &cent->currentState;

    /* 0x3001ecb8: MOV AL,[EBX+8]; TEST AL,AL; JS -> eFlags bit 7 = EF_NODRAW. */
    if (s1->eFlags & EF_NODRAW)
        return;

    CG_PreProcess_GetDObj(s1->number, s1->eType, cgs.gameModels[s1->modelIndex]);

    dobj = trap_GetDObj(s1->number);
    if (!dobj)
        return;

    memset(&ent, 0, sizeof(ent));
    VectorCopy(cent->lerpOrigin, ent.origin);
    VectorCopy(cent->lerpOrigin, ent.oldorigin);
    VectorCopy(ent.origin, ent.lightingOrigin);
    ent.lightingOrigin[2] += CG_ET11_LIGHTING_Z_OFFSET;
    ent.renderfx = RF_LIGHTING_ORIGIN;
    AnglesToAxis(cent->lerpAngles, ent.axis);
    ent.dobj = dobj;
    ent.owner = cent;
    ent.reType = RT_MODEL;

    trap_R_AddRefEntityToScene(&ent);
}
