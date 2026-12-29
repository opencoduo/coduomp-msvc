// Source: uo_cgame_mp_x86.dll 0x30021ea0..0x30021f9d
//
// CG_PreProcess_GetDObj — refresh the per-entity DObj model registration
// for the client entity whose table index is `entityNum` (register argument ESI).
// Given the entity's eType and its animTreeParam (a registered model handle), it:
//   1. acquires the entity's engine DObj handle (CG_DOBJ_GET_HANDLE / trap 0xa5),
//   2. wraps the model handle into an engine DObj/model object
//      (CG_DOBJ_WRAP_MODEL / trap 0x32),
//   3. if a DObj is already registered for this index but the cached (key,handle)
//      pair differs, releases the stale registration (CG_SAFE_CLIENT_DOBJ_FREE /
//      trap 0xa8) and clears the cached info,
//   4. builds a one-element DObj model set for the new handle
//      (CG_CLIENT_DOBJ_CREATE / trap 0xa7), and for the MG42 eType (11) first
//      constructs the weapon anim tree (CG_GetMG42Anims, 0x3001e960)
//      and instantiates it (CG_XANIM_CREATE_TREE / trap 134 == 0x86), then
//   5. caches the new (eType, dObjHandle) pair back into the DObj-info table.
// Returns the acquired DObj handle (EAX) on the build path; returns 0 on the
// early-out paths (no handle / already up to date).
// The name
// CG_PreProcess_GetDObj is the caller-observed name already recorded in
// client_recovered.h for 0x30021ea0 (assigned by the CG_General reconstruction),
// adopted here; the DObj-info table names (cg.dObjInfoKeys/cg.dObjInfoHandles)
// follow the same-module cgame PPC accessor cluster CG_SetDObjInfo /
// CG_CheckDObjInfoMatches / CG_Free*DObjInfo. Exact engine symbol unproven (no
// cgame syscall-id table recovered); role-named from behavior + call graph.
//
// ABI (proven from the callers at 0x3001e469 / 0x3001e731 / 0x3001ecd9 /
// 0x3001efb6 / 0x3001f29d / 0x30021699): entityNum in ESI (register argument),
// eType and animTreeParam as two caller-cleaned 32-bit stack args (callers do
// `push <param1>; push <eType>; call`). Callee saves EBX/EBP/EDI/ESI and reserves
// 0x10 bytes of frame (SUB ESP,0x10). Plain RET (caller cleans the two stack
// args). The register+stack mix is documented here, not encoded as a
// calling-convention attribute, for the syntax-only build.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

DObj *CG_PreProcess_GetDObj(int32_t entityNum, int32_t eType, int32_t animTreeParam)
{
    /* One DObjModel descriptor handed to CG_CLIENT_DOBJ_CREATE. Recovered
     * from the 0x10-byte frame reservation (SUB ESP,0x10) written at
     * 0x30021f51..0x30021f62: +0x00 model, +0x04 tagName = NULL,
     * +0x08 modelIndex as a signed 16-bit word, +0x0c ignoreCollision = 1.
     * The original leaves abiGap_00a untouched; the engine skips that word. */
    DObjModel element;

    /* 30021ea5 MOV EBP,[ESP+0x20] -> arg1 (animTreeParam), the model handle to wrap. */
    int32_t modelHandle = animTreeParam;

    /* 30021eaa PUSH ESI saves entityNum immediately before 30021eab pushes
     * syscall 0xa5. The original variadic i386 syscall therefore observes that
     * saved ESI word as argument 1 even though there is no second explicit PUSH
     * at this call site. Spell out the implicit stack argument in portable
     * source; otherwise a native 64-bit build passes unrelated stack contents
     * to CG_DOBJ_GET_HANDLE. 30021eb9 then saves the returned handle in EBX. */
    DObj *dObjHandle = trap_GetDObj(entityNum);

    /* 30021eb6 PUSH EBP / PUSH 0x32 / CALL -> CG_DOBJ_WRAP_MODEL(modelHandle);
     *   30021ec6 MOV EDI,EAX. Both syscall arg blocks cleaned by ADD ESP,0x10. */
    XModel *wrappedModel = trap_R_GetXModelByHandle(modelHandle);
    XAnimTree *animTreeInstance;
    XAnim *masterTree;

    /* EBX = dObjHandle (trap 0xa5), EDI = wrappedModel (trap 0x32). A live
     * DObj whose cached (eType, model) pair still matches is kept; otherwise
     * it is released and the cache cleared. */
    if (dObjHandle != NULL) {
        if (wrappedModel != NULL && CG_CheckDObjInfoMatches(entityNum, (uint32_t)eType, wrappedModel)) {
            return dObjHandle;
        }
        CG_SafeDObjFree(entityNum);
        dObjHandle = NULL;
    }

    /* The shared `return dObjHandle` epilogue (MOV EAX,EBX) sits after the
     * create path, as the trailing statement of the function. */
    if (wrappedModel != NULL) {
        /* 30021f11..30021f41: only the turret/MG42 eType (11) builds a weapon anim
         * tree; both failure tests share the XOR EAX,EAX default, and EBX keeps eType
         * for the cache store below. */
        if ((masterTree = CG_GetAnimations(eType, entityNum)) != NULL) {
            animTreeInstance = trap_XAnimCreateTree(masterTree);
        } else {
            animTreeInstance = NULL;
        }

        /* 30021f51..30021f62: element = { wrappedModel, NULL, (int16_t)modelHandle, 1 },
         * stored model, modelIndex, tagName, ignoreCollision. */
        element.model = wrappedModel;
        element.modelIndex = (int16_t)modelHandle;
        element.tagName = NULL;
        element.ignoreCollision = 1;

        /* 30021f43 PUSH ESI / PUSH EAX / PUSH 0x1 / LEA ECX,[ESP+0x18] / PUSH ECX /
         *   PUSH 0xa7 / CALL -> CG_CLIENT_DOBJ_CREATE(&element, 1, animTreeInstance,
         *   entityNum). ADD ESP shared with the following syscall's cleanup. */
        trap_DObjCreate(&element, 1, animTreeInstance, entityNum);

        /* 30021f70..0x30021f84 publishes both cache words between pushing the
         * entity-number argument and invoking CG_DOBJ_GET_HANDLE. In logical source
         * order, both stores therefore precede the re-acquisition callback. */
        CG_SetDObjInfo(entityNum, (uint32_t)eType, wrappedModel);
        return trap_GetDObj(entityNum);

        /* 30021f8d.. epilogue: the build path returns via 0x30021f93 (RET) WITHOUT the
         *   `MOV EAX,EBX` that the 0x30021f94 early-return path uses, so EAX still holds
         *   the result of the final CG_DOBJ_GET_HANDLE call. */
    }

    return dObjHandle;
}
