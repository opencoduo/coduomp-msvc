// Source: uo_cgame_mp_x86.dll 0x3001f260..0x3001f3be
//
// CG_ScriptMover — the eType == 8 (ET_SCRIPTMOVER) arm of the
// CG_ProcessEntity render dispatch.
//
// It was matched
// only by byte size (win 0x15e == corpus 0x15e), exactly the size matching the
// contract forbids, and the body contradicts it (no link/parent fixup — it builds
// and submits a refEntity_t). Call-graph proof of the real identity: the
// CG_ProcessEntity jump table (0x30022228, indexed by cent->currentState.eType) has
// element 8 = 0x30022248 -> thunk 0x300221d6, whose body is
// `PUSH EBX; CALL 0x3001f260; ADD ESP,4; ...; RET` — i.e. this function is the
// eType-8 handler, invoked with the centity_t as one 32-bit stack
// arg (cdecl, caller cleanup). The shared header already declares this exact
// address as CG_ScriptMover (ET_SCRIPTMOVER = 8); that role name
// is adopted here.
//
// Shape: this handler is CG_AddCEntity_General (0x3001e430) plus CG_Mover's
// (0x3001f120) static-inline-model branch:
//   * Like CG_General, it (re)binds the entity's DObj anim tree via
//     CG_PreProcess_GetDObj(cent->currentState.eType, cgs.gameModels[modelIndex])
//     (entityNum in ESI), and — on the DObj-model path — fills the lighting origin via
//     CG_LockLightingOrigin(cent, &re) before submitting.
//   * Like CG_Mover, it early-outs on a null DObj skeleton only when
//     solid != SOLID_BMODEL, and when
//     solid == SOLID_BMODEL it draws a static
//     inline/brush model instead (reType 0, hModel = cgs.inlineDrawModel[itemIndex]).
//
// The axis is built the same way CG_Mover builds it: AngleVectors (0x3004a200,
// register ABI EDX=angles, ESI=forward, EDI=right, EBX=up) gives forward/right/up,
// then axis[0]=forward, axis[1] = 0.0f - right (per-component FLD 0.0 / FSUB, the
// 0.0f constant at .rdata 0x3007bcec — dumped `00 00 00 00`), axis[2]=up: the
// standard negate-right AnglesToAxis. CG_General instead calls the packaged
// AnglesToAxis (0x3004c200); both yield the same basis. The `right` scratch
// vector lives off-refEntity (frame slot [ESP+0x14]) and is discarded.
//
// ABI / frame: cent arrives as one 32-bit stack arg. The prologue snapshots the
// MSVC /GS stack cookie ([0x30081650]) into the frame and the epilogue hands it to
// __security_check_cookie (0x30061639); that guards the on-stack refEntity_t and is
// a compiler artifact, not source-level behavior. The register-arg ABI of the
// callees is documented, not encoded as attributes, per the contract.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include <string.h>
#include "math/vector_macros.h"


void CG_ScriptMover(centity_t *cent /* one 32-bit stack arg */)
{
    refEntity_t ent;
    entityState_t *s1;
    struct DObj_s *dobj;

    s1 = &cent->currentState;

    /* 0x3001f27c: MOV AL,[cent+8]; TEST AL,AL; JS -> skip rendering when eFlags bit 7
     * (EF_NODRAW) is set. */
    if (s1->eFlags & EF_NODRAW)
        return;

    CG_PreProcess_GetDObj(s1->number, s1->eType, cgs.gameModels[s1->modelIndex]);

    dobj = trap_GetDObj(s1->number);
    if (s1->solid != SOLID_BMODEL && !dobj)
        return;

    memset(&ent, 0, sizeof(ent));
    VectorCopy(cent->lerpOrigin, ent.origin);
    VectorCopy(ent.origin, ent.oldorigin);
    AnglesToAxis(cent->lerpAngles, ent.axis);
    ent.renderfx = RF_NOSHADOW;

    /* get the model, either as a DObj or a bmodel */
    if (s1->solid != SOLID_BMODEL) {
        ent.dobj = dobj;
        ent.owner = cent;
        ent.reType = RT_MODEL;
        CG_LockLightingOrigin(cent, &ent);
        trap_R_AddRefEntityToScene(&ent);
    } else {
        /* The unsigned 9-bit wire field exactly spans this 512-entry table. */
        ent.hModel = cgs.inlineDrawModel[s1->itemIndex];
        ent.reType = RT_BRUSH_MODEL;
        trap_R_AddRefEntityToScene(&ent);
    }
}
