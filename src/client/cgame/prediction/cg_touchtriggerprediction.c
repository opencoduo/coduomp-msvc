// Source: uo_cgame_mp_x86.dll 0x30035710..0x300357c2
//
// CG_TouchTriggerPrediction (0x30035710) — the per-frame consumer of the
// trigger list cg_triggerEntities[0..cg_numTriggerEntities) that
// CG_BuildSolidList (0x30035030) populates. It is a sibling of
// CG_PointContents (0x30035420) and walks the same centity_t
// source objects, with mode-gated predicted item touching.
//
// High-level behavior proven from the machine code:
//   - Read cg.predictedPlayerState.pmType (0x304831c8). If it is >= 6, or if it is not one of {0,1,4},
//     do nothing this frame (the loop is only entered for modes 0, 1, and 4).
//   - EBP = (cg.predictedPlayerState.pmType == 4) is precomputed as the item-touch gate.
//   - For each entity in cg_triggerEntities[0..cg_numTriggerEntities):
//       * If entity->currentState.eType == 3 AND cg.predictedPlayerState.pmType != 4, run the predicted item
//         touch CG_TouchItem(entity) and move to the next entity.
//       * Otherwise, if entity->currentState.solid == SOLID_BMODEL, resolve its inline model;
//         on a non-zero handle, issue CG_CM_BOX_TRACE into a local trace-result
//         buffer, passing the shared view vector (0x304831d8, twice) and this
//         pmove bounds buffers (cg_pmove.mins/maxs), the
//         shader handle, and a trailing -1.
//
// REJECTED: SnapVectorTowards is a pure vector-rounding math
// helper with no system calls and no global-array walk. This function issues two
// collision-model system calls, iterates the trigger list, and calls CG_TouchItem.
// The replacement name is confirmed by the same-module symbol-bearing Mac binary.
//
// ABI: no arguments, no return value; plain RET (no RET imm). SUB ESP,0x30 reserves
// the 48-byte trace_t out buffer for the projection trap. EBP/ESI/EDI are
// callee-saved (pushed lazily and popped on the taken exits). ESI is the loop index
// i; EDI holds the current entity pointer, then is reused to hold the shader handle.
//
// cg_triggerEntities[] is declared as centity_t*[256]. The entity pointer is
// forwarded directly to CG_TouchItem through its canonical centity type.

#include <stddef.h>
#include <stdint.h>

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "reference_static_assert.h"

// Offsets this function proves against the machine code (i386, 4-byte pointers):
REFERENCE_STATIC_ASSERT(cg_touchtriggerprediction_44, offsetof(centity_t, currentState.eType) == 0x04); /* "centity_t.eType at +0x04 (CMP [EDI+4],3)" */
REFERENCE_STATIC_ASSERT(cg_touchtriggerprediction_46, offsetof(centity_t, currentState.itemIndex) == 0x8c); /* "centity_t.itemIndex at +0x8c (MOV EDI,[EDI+0x8c])" */
REFERENCE_STATIC_ASSERT(cg_touchtriggerprediction_48, offsetof(centity_t, currentState.solid) == 0xa0); /* "centity_t.solid at +0xa0 (CMP [EDI+0xa0],0xffffff)" */

void CG_TouchTriggerPrediction(void)
{
    int32_t i;
    trace_t trace;
    entityState_t *ent;
    int32_t cmodel;
    centity_t *cent;
    qboolean spectator;

    // 30035710..3003571b: dead modes do not process triggers.
    if (cg.predictedPlayerState.pmType >= PM_TYPE_DEAD) {
        return;
    }

    // 30035721..3003572c: spectators skip predicted item pickup but still
    // reach inline brush triggers; the equality is materialized with SETE.
    spectator = (cg.predictedPlayerState.pmType == PM_TYPE_SPECTATOR);

    // 30035729..30035737: only normal, linked, and spectator modes continue.
    if (cg.predictedPlayerState.pmType != PM_TYPE_NORMAL &&
        cg.predictedPlayerState.pmType != PM_TYPE_LINKED && !spectator) {
        return;
    }

    for (i = 0; i < cg_numTriggerEntities; i++) {
        cent = cg_triggerEntities[i];
        ent = &cent->currentState;

        if (ent->eType == ET_ITEM && !spectator) {
            CG_TouchItem(cent);
            continue;
        }

        if (ent->solid != SOLID_BMODEL) {
            continue;
        }

        cmodel = trap_CM_InlineModel(ent->itemIndex);
        if (!cmodel) {
            continue;
        }

        // 3003578a..300357ae: the trace result is not consumed by this build.
        trap_CM_BoxTrace(&trace, cg.predictedPlayerState.psOrigin, cg.predictedPlayerState.psOrigin, cg_pmove.mins, cg_pmove.maxs, cmodel, -1);
    }
}
