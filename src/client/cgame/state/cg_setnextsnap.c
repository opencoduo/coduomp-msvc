// Source: uo_cgame_mp_x86.dll 0x3003cc10..0x3003d21c
//
// CG_SetNextSnap - install and transition the incoming snapshot. The former
// CG_FakeTrajectoryEffects label was a size-only match; the cg.nextSnap store,
// interpolation math, client-state refresh, and entity transition graph prove
// the same-module CG_SetNextSnap identity.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <stdint.h>
#include <string.h>

void CG_SetNextSnap(snapshot_t *snap)
{
    int num;
    int j;
    clientState_t *cl;
    clientInfo_t *ci;
    entityState_t *es;
    centity_t *cent;
    const char *str;

    cg.nextSnap = snap;
    trap_DObjInvalidateSkels();

    CG_SetFrameInterpolation();

    CG_ExecuteNewServerCommands(snap->serverCommandSequence);

    for (num = 0; num < snap->numClients; num++) {
        cl = &snap->clients[num];
        ci = &bgs.clientinfo[cl->clientNum];

        ci->obituaryTeam = ci->infoValid ? ci->team : cl->team;
        ci->infoValid = 1;
        ci->moduleState.active = 1;
        ci->clientNum = cl->clientNum;
        ci->team = cl->team;

        if (strcmp(ci->name, cl->name)) {
            if (ci->name[0])
                CG_GameMessage(
                    va("%s^7 %s %s", ci->name, CG_SafeTranslateString("CGAME_PLAYERRENAMES"), cl->name));
            Q_strncpyz(ci->name, cl->name, sizeof(ci->name));
        }

        str = CG_ConfigString(cl->modelindex + CS_MODELS);
        if (strcmp(ci->modelName, str)) {
            Q_strncpyz(ci->modelName, str, sizeof(ci->modelName));
            ci->dobjNeedsUpdate = 1;
        }

        for (j = 0; j < CLIENT_STATE_ATTACHMENT_COUNT; j++) {
            str = CG_ConfigString(cl->attachModelIndex[j] + CS_MODELS);
            if (strcmp(ci->attachModelNames[j], str)) {
                Q_strncpyz(ci->attachModelNames[j], str, sizeof(ci->attachModelNames[j]));
                ci->dobjNeedsUpdate = 1;
            }
            str = CG_ConfigString(cl->attachTagIndex[j] + CS_TAGS);
            if (strcmp(ci->attachTagNames[j], str)) {
                Q_strncpyz(ci->attachTagNames[j], str, sizeof(ci->attachTagNames[j]));
                ci->dobjNeedsUpdate = 1;
            }
        }
    }

    CG_UpdateHandViewmodels(CG_ConfigString(snap->ps.viewModelIndex + CS_MODELS));

    cg.crosshairHealthEntNum = snap->ps.stats[STAT_IDENT_CLIENT_NUM];
    cg.crosshairHealth = snap->ps.stats[STAT_IDENT_CLIENT_HEALTH];

    if (snap->ps.psClientNum != cg.snap->ps.psClientNum)
        cg_entities[cg.snap->ps.psClientNum].currentValid = 0;

    if (snap->ps.playerStateFlags & PSF_PLAYER_ENTITY_MASK) {
        cent = &cg_entities[snap->ps.psClientNum];
        BG_PlayerStateToEntityState(&snap->ps, &cent->nextState, qfalse);
        if (cg.mapRestart || snap->ps.stats[STAT_SPAWN_COUNT] != cg.snap->ps.stats[STAT_SPAWN_COUNT] ||
            snap->ps.psClientNum != cg.snap->ps.psClientNum) {
            cg.snap->ps = snap->ps;
            CG_ResetEntity(cent);
            CG_Respawn();
        } else if (!cent->currentValid || ((cent->nextState.eFlags ^ cent->currentState.eFlags) & EF_DOBJ_STATE_CHANGED)) {
            cg.snap->ps = snap->ps;
            CG_ResetEntity(cent);
            cg.predictedError[0] = cg.predictedError[1] = cg.predictedError[2] = 0;
        }
    } else if (cg.mapRestart || snap->ps.stats[STAT_SPAWN_COUNT] != cg.snap->ps.stats[STAT_SPAWN_COUNT] ||
               snap->ps.psClientNum != cg.snap->ps.psClientNum) {
        cg.snap->ps = snap->ps;
        CG_Respawn();
    }

    for (num = 0; num < snap->numEntities; num++) {
        es = &snap->entities[num];
        cent = &cg_entities[es->number];
        memcpy(&cent->nextState, es, sizeof(entityState_t));
        if (!cent->currentValid || ((cent->currentState.eFlags ^ es->eFlags) & EF_DOBJ_STATE_CHANGED))
            CG_ResetEntity(cent);
    }

    for (num = 0; num < snap->numClients; num++) {
        cent = &cg_entities[snap->clients[num].clientNum];
        CG_UpdatePlayerDObj(cent);
    }

    // sort out solid entities
    CG_BuildSolidList();

    for (num = 0; num < snap->numEntities; num++)
        CG_CheckPreEvents(&cg_entities[snap->entities[num].number]);
}
