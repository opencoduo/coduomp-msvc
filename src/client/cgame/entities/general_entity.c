// Source: uo_cgame_mp_x86.dll 0x3001e430..0x3001e50c
//
// CG_General — the eType-0 handler of CG_ProcessEntity's dispatch.
//
// This function loads no cvars and reads no shellshock config;
// it builds and submits a render entity. Call-graph proof of the real identity:
//   * The dispatcher at 0x30022170 does `MOV EBX,EAX; CALL 0x3001e7f0; CMP [EBX+4],0xf;
//     JA default; JMP [0x30022228 + eType*4]`. That 16-entry jump table's element 0 is
//     0x30022196, whose body is `CALL 0x3001e430; POP..; RET` — i.e. this function is
//     the eType==0 arm.
//   * Its caller 0x3001f6f0 checks `[ESI+4] < 0x10` (eType < 16), calls the weapon-angle
//     lerp 0x30021d30, then `MOV EAX,ESI; CALL 0x30022170`. So the dispatched object is a
//     centity_t with eType at +4 and lerpOrigin at +0x208.
//   In id-Tech/CoD, CG_ProcessEntity switches on cent->currentState.eType and routes
//   ET_GENERAL (0) to CG_General, which builds an RT_MODEL render entity, orients it,
//   sets the DObj model handle and lighting origin, and submits it — exactly this body.
//
// Behavior (proven from the bytes):
//   1. /GS frame: snapshot __security_cookie into the frame; verify via
//      __security_check_cookie (0x30061639) on exit. Not source-level; omitted from body.
//   2. `MOV AL,[EBX+8]; TEST AL,AL; JS 0x3001e4fa` — if the low byte of cent->currentState.eFlags has
//      bit 7 set (EF_NODRAW = 0x80), skip everything and return.
//   3. Refresh the entity's DObj weapon anim tree: load
//      cgs.gameModels[cent->currentState.modelIndex] from the registered-model table at
//      0x304480e4, and call CG_PreProcess_GetDObj(cent->currentState.eType, thatParam) with
//      ESI = cent->currentState.number (register arg). It is caller-cleaned (plain RET); the two
//      pushed args' cleanup is deferred and folded into the `ADD ESP,0x10` after the
//      following trap 0xa5 call, so no `ADD ESP,8` follows the CALL at 0x3001e469 itself.
//   4. `handle = cgame_syscall(CG_DOBJ_GET_HANDLE, cent->currentState.number)`
//      (`PUSH [EBX]; PUSH 0xa5; CALL [cgame_syscall]; ADD ESP,0x10` — this 0x10 also
//      cleans the two anim-tree args pushed in step 3). ESI = handle.
//      `TEST ESI,ESI; JZ 0x3001e4fa` — a zero handle means no DObj: skip and return.
//   5. Build an on-stack refEntity_t: REP STOSD zero-fills 0x27 (39) dwords = 0x9c =
//      sizeof(refEntity_t) (memset), then:
//        - origin    = cent->lerpOrigin (raw dword copies of +0x208/+0x20c/+0x210)
//        - oldorigin  = cent->lerpOrigin (same three dwords)
//        - axis      = AnglesToAxis(cent->lerpAngles, re.axis) (0x4c200)
//                       (EAX = &re.axis @ ESP+0x24, EDX = &cent->lerpAngles @ +0x214)
//        - re.dobj       = handle (ESI, store at re+0x90)
//        - re.owner      = cent   (EBX, store at re+0x94)
//        - re.reType     = RT_MODEL (1)
//        - CG_LockLightingOrigin(cent, &re) (ECX = cent, EDX = &re): fills
//          re.lightingOrigin and OR-s in RF_LIGHTING_ORIGIN.
//   6. Submit: `MOV EAX,EDX(=&re); PUSH EAX; PUSH 0x3d; CALL [cgame_syscall]; ADD ESP,8`
//      = trap_R_AddRefEntityToScene(&re).
//
// The register-arg ABI (cent in EBX) and the /GS cookie save/verify are i386
// calling-convention details, recorded here and expressed as plain C, per the contract.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include <string.h>
#include "math/vector_macros.h"


void CG_General(centity_t *cent /* EBX */)
{
    refEntity_t ent;
    entityState_t *s1;
    struct DObj_s *dobj;

    s1 = &cent->currentState;

    /* 0x3001e448: MOV AL,[EBX+8]; TEST AL,AL; JS -> low byte's sign bit = eFlags bit 7. */
    if (s1->eFlags & EF_NODRAW)
        return;

    CG_PreProcess_GetDObj(s1->number, s1->eType, cgs.gameModels[s1->modelIndex]);

    dobj = trap_GetDObj(s1->number);
    if (!dobj)
        return;

    memset(&ent, 0, sizeof(ent));
    VectorCopy(cent->lerpOrigin, ent.origin);
    VectorCopy(cent->lerpOrigin, ent.oldorigin);
    AnglesToAxis(cent->lerpAngles, ent.axis);
    ent.dobj = dobj;
    ent.owner = cent;
    ent.reType = RT_MODEL;
    CG_LockLightingOrigin(cent, &ent);

    trap_R_AddRefEntityToScene(&ent);
}
