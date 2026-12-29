// Source: uo_cgame_mp_x86.dll 0x3001f810..0x3001fb71

#include <string.h>

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"


/*
 * CG_AddPacketEntities (0x3001f810) — the cgame per-frame entity add pass.
 *
 * Named by behavior + call graph, NOT by size. Proven from:
 *   - iterating cg.nextSnap->entities[0..numEntities) twice (stride 0xf4 = the
 *     CoD entityState_t size), the classic CG_AddPacketEntities loop shape;
 *   - CG_ProcessEntity (0x30022170) being invoked on each entity and on
 *     cg.predictedPlayerEntity, i.e. adding client entities to the scene;
 *   - BG_PlayerStateToEntityState (0x30006590) projecting cg.predictedPlayerState
 *     into the local-player entityState template, then MOVSD.REP-copying that
 *     0x3d-dword (244-byte = entityState_t) template into cg.predictedPlayerEntity;
 *   - the DObj begin/anim-advance/notetrack traps (0x97/0x98/0x99) that drive
 *     each entity's skeletal animation.
 * Its sole caller is the top-level frame builder at 0x30042160.
 *
 * ABI: no arguments (the caller `CALL 0x3001f810` with nothing set up), void
 * return. Callee-saved EBX/EBP/ESI/EDI pushed; a 0x14-byte stack frame holds the
 * FILD/FSTP float scratch ([esp+0x14]) and the three AngleVectors forward-vector
 * temporaries ([esp+0x18..0x20]). EBP is used as the constant 0 (XOR EBP,EBP)
 * throughout — reflected below as the literal 0 / qfalse it holds.
 */

void CG_AddPacketEntities(void)
{
    int num;
    DObj *obj;
    centity_t *cent;

    trap_DObjInvalidateSkels();

    for (num = 0; num < cg.nextSnap->numEntities; num++) {
        obj = trap_GetDObj(cg.nextSnap->entities[num].number);
        if (obj) {
            CG_DObjUpdateInfo(obj);
            CG_ProcessClientNoteTracks(cg.nextSnap->entities[num].number);
        }
    }

    cg.shakeExternAmplitude = 0;

    /* The auto-rotating previews all share the same axes. */
    cg.dobjPreviewOrientations[0].angles[0] = 0;
    cg.dobjPreviewOrientations[0].angles[1] = (cg.time & 4095) * 360 / 4095.0f;
    cg.dobjPreviewOrientations[0].angles[2] = 0;

    cg.dobjPreviewOrientations[1].angles[0] = 0;
    cg.dobjPreviewOrientations[1].angles[1] = (cg.time & 2047) * 360 / 2048.0f;
    cg.dobjPreviewOrientations[1].angles[2] = 0;

    cg.dobjPreviewOrientations[2].angles[0] = 0;
    cg.dobjPreviewOrientations[2].angles[1] = (cg.time & 1023) * 360 / 1024.0f;
    cg.dobjPreviewOrientations[2].angles[2] = 0;

    AnglesToAxis(cg.dobjPreviewOrientations[0].angles, &cg.dobjPreviewOrientations[0].forward);
    AnglesToAxis(cg.dobjPreviewOrientations[1].angles, &cg.dobjPreviewOrientations[1].forward);
    AnglesToAxis(cg.dobjPreviewOrientations[2].angles, &cg.dobjPreviewOrientations[2].forward);

    /* Generate and add the entity from the playerstate. */
    BG_PlayerStateToEntityState(&cg.predictedPlayerState, &cg.predictedPlayerEntity.nextState, qfalse);
    memcpy(&cg.predictedPlayerEntity.currentState, &cg.predictedPlayerEntity.nextState, sizeof(entityState_t));

    if (cg.nextSnap->ps.playerStateFlags & PSF_PLAYER_ENTITY_MASK) {
        obj = trap_GetDObj(cg.nextSnap->ps.psClientNum);
        if (obj) {
            CG_DObjUpdateInfo(obj);
            CG_ProcessClientNoteTracks(cg.nextSnap->ps.psClientNum);
        }
        CG_AddCEntity(&cg.predictedPlayerEntity);
    }

    /* Add each entity sent over by the server. */
    for (num = 0; num < cg.nextSnap->numEntities; num++) {
        cent = &cg_entities[cg.nextSnap->entities[num].number];
        CG_AddCEntity(cent);
    }

    if (cg_dumpAnims.integer >= 0 && cg_dumpAnims.integer < MAX_GENTITIES && !cg_paused.integer) {
        obj = trap_GetDObj(cg_dumpAnims.integer);
        if (obj)
            trap_DObjDisplayAnim(obj);
    }
}
