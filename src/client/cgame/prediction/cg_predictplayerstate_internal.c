// Source: uo_cgame_mp_x86.dll 0x30035800..0x30036069
//
// CG_PredictPlayerState_Internal replays the buffered usercmd window through
// Pmove, applies mover and prediction-error correction, and transitions the
// resulting local player state (Q3 cg_predict.c CG_PredictPlayerState shape).

#include "../client_recovered.h"
#include "../globals.h"
#include "math/vector_macros.h"

#include <math.h>

enum {
    CMD_BACKUP = 128,
    ET_VEHICLE_PUSH = 12
};

#define PITCH 0
#define YAW 1
#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)
#define ANGLE2SHORT(x) ((int)((x) * 65536 / 360) & 65535)

/* 0x300357d0: the pmove entity-type callback published below. */
int CG_EntityType(int entityNum)
{
    if (!cg_entities[entityNum].currentValid)
        return -1;
    return cg_entities[entityNum].currentState.eType;
}

/* 0x300357f0: file-local trap 130 wrapper; CG_PredictPlayerState_Internal
 * inlines it and /GL keeps the out-of-line copy (no other reference). */
static int CG_IsInMatchTimeout(void)
{
    return trap_CL_IsInMatchTimeout();
}

void CG_PredictPlayerState_Internal(void)
{
    int cmdNum, current;
    playerState_t oldPlayerState;
    qboolean moved;
    usercmd_t oldestCmd;
    usercmd_t latestCmd;
    vec3_t deltaAngles;
    centity_t *pushEnt = NULL;

    // demo playback just copies the moves
    if (cg.demoPlayback || (cg.snap->ps.playerStateFlags & PSF_FOLLOWING)) {
        CG_InterpolatePlayerState(qfalse);
        return;
    }

    // non-predicting local movement will grab the latest angles
    if (cg_nopredict.integer || cg_synchronousClients.integer) {
        CG_InterpolatePlayerState(qtrue);
        return;
    }

    // prepare for pmove
    cg_pmove.ps = &cg.predictedPlayerState;
    cg_pmove.trace = CG_TraceCapsule;
    cg_pmove.trace2 = CG_TraceCapsule;
    cg_pmove.trace3 = CG_TraceCapsule;
    cg_pmove.pointContents = CG_PointContents;
    cg_pmove.entityType = CG_EntityType;
    cg_pmove.adsInputBlocked = CG_IsInMatchTimeout();
    if (cg_pmove.ps->pmType >= PM_TYPE_DEAD) {
        cg_pmove.traceMask = MASK_DEADSOLID;
    } else {
        cg_pmove.traceMask = MASK_PLAYERSOLID;
    }
    if (cg.snap->ps.pmType == PM_TYPE_SPECTATOR) {
        cg_pmove.traceMask &= ~(CONTENTS_BODY | CONTENTS_PLAYERCLIP);
    }

    current = trap_GetCurrentCmdNumber();

    // if we don't have the commands right after the snapshot, we
    // can't accurately predict a current position, so just freeze at
    // the last good position we had
    cmdNum = current - CMD_BACKUP + 1;
    if (!trap_GetUserCmd(cmdNum, &oldestCmd)) {
        if (cg_showmiss.integer) {
            CG_Printf("exceeded PACKET_BACKUP on commands\n");
        }
        return;
    }

    // save the state before the pmove so we can detect transitions
    oldPlayerState = cg.predictedPlayerState;

    // get the latest command so we can know which commands are from previous map_restarts
    trap_GetUserCmd(current, &latestCmd);

    // get the most recent information we have, even if
    // the server time is beyond our current cg.time,
    // because predicted player positions are going to
    // be ahead of everything else anyway
    cg.predictedPlayerState = cg.nextSnap->ps;
    cg.physicsTime = cg.nextSnap->serverTime;

    VectorClear(cg_pmove.viewClampTargetAngles);
    VectorClear(cg_pmove.viewClampMaxDeltas);
    if (cg_pmove.ps->entityStateFlags & EF_IN_VEHICLE) {
        if (cg_entities[cg_pmove.ps->viewLockedEntityNum].currentValid) {
            VectorCopy(cg_entities[cg_pmove.ps->viewLockedEntityNum].lerpAngles, cg_pmove.viewClampTargetAngles);
            if (cg_pmove.ps->vehicleType == 1 && cg_pmove.ps->vehiclePosition == 3) {
                cg_pmove.viewClampMaxDeltas[YAW] = 70;
                cg_pmove.viewClampMaxDeltas[PITCH] = 60;
            }
        }
    }

    cg.currentWeaponInfo = (weaponInfo_t *)BG_GetInfoForWeapon(cg.predictedPlayerState.currentWeapon);

    if (pmove_msec.integer < 8) {
        trap_Cvar_SetVar(&pmove_msec, "8");
    } else if (pmove_msec.integer > 33) {
        trap_Cvar_SetVar(&pmove_msec, "33");
    }

    cg_pmove.pmove_msec_min = pmove_fixed.integer;
    cg_pmove.pmove_msec_max = pmove_msec.integer;

    // run cmds
    moved = qfalse;
    for (cmdNum = current - CMD_BACKUP + 1; cmdNum <= current; cmdNum++) {
        vec3_t mins, maxs;
        trace_t trace;

        // get the command
        trap_GetUserCmd(cmdNum, &cg_pmove.command);

        if (cg_pmove.pmove_msec_min) {
            PM_UpdateViewAngles(cg_pmove.ps, &cg_pmove.command, CG_TraceCapsule);
        }

        // don't do anything if the time is before the snapshot player time
        if (cg_pmove.command.commandTime <= cg.predictedPlayerState.commandTime) {
            continue;
        }

        // don't do anything if the command was from a previous map_restart
        if (cg_pmove.command.commandTime > latestCmd.commandTime) {
            continue;
        }

        if (!trap_GetUserCmd(cmdNum - 1, &cg_pmove.oldCommand)) {
            continue;
        }

        // check for a prediction error from last frame
        // on a lan, this will often be the exact value
        // from the snapshot, but on a wan we will have
        // to predict several commands to get to the point
        // we want to compare
        if (cg.predictedPlayerState.commandTime == oldPlayerState.commandTime) {
            vec3_t delta;
            float len;
            vec3_t adjusted;

            CG_AdjustPositionForMover(cg.predictedPlayerState.psOrigin, cg.predictedPlayerState.groundEntityNum, cg.physicsTime, cg.oldTime, adjusted, deltaAngles);
            cg.predictedPlayerState.deltaAngles[YAW] += ANGLE2SHORT(deltaAngles[YAW]);

            if (cg_showmiss.integer) {
                if (oldPlayerState.psOrigin[0] != adjusted[0] || oldPlayerState.psOrigin[1] != adjusted[1] || oldPlayerState.psOrigin[2] != adjusted[2]) {
                    CG_Printf("prediction error\n");
                }
            }
            delta[0] = oldPlayerState.psOrigin[0] - adjusted[0];
            delta[1] = oldPlayerState.psOrigin[1] - adjusted[1];
            delta[2] = oldPlayerState.psOrigin[2] - adjusted[2];
            len = (float)sqrt(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);
            if (len > 0.1f) {
                if (cg_showmiss.integer) {
                    CG_Printf("Prediction miss: %f\n", len);
                }
                if (cg_errorDecay.integer) {
                    int t;
                    float f;

                    t = cg.time - cg.predictedErrorTime;
                    f = (cg_errorDecay.value - t) / cg_errorDecay.value;
                    if (f < 0) {
                        f = 0;
                    }
                    if (f > 0 && cg_showmiss.integer) {
                        CG_Printf("Double prediction decay: %f\n", f);
                    }
                    cg.predictedError[0] *= f;
                    cg.predictedError[1] *= f;
                    cg.predictedError[2] *= f;
                } else {
                    VectorClear(cg.predictedError);
                }
                cg.predictedError[0] += delta[0];
                cg.predictedError[1] += delta[1];
                cg.predictedError[2] += delta[2];
                cg.predictedErrorTime = cg.oldTime;
            }
        }

        if (cg_pmove.pmove_msec_min) {
            cg_pmove.command.commandTime = ((cg_pmove.command.commandTime + pmove_msec.integer - 1) / pmove_msec.integer) * pmove_msec.integer;
        }

        if (cg_norender.integer) {
            cg_pmove.command.buttons = 0;
            cg_pmove.command.forwardmove = 0;
            cg_pmove.command.rightmove = 0;
            cg_pmove.command.upmove = 0;
            cg_pmove.command.wbuttons &= PM_WBUTTON_STANCE_MASK;
            VectorCopy(cg_pmove.oldCommand.angles, cg_pmove.command.angles);
            if (cg_pmove.command.commandTime - cg.predictedPlayerState.commandTime > 1) {
                cg_pmove.command.commandTime = cg.predictedPlayerState.commandTime + 1;
            }
        }

        VectorCopy(cg_pmove.ps->playerMins, mins);
        VectorCopy(cg_pmove.ps->playerMaxs, maxs);
        if (cg_pmove.ps->playerStateFlags & PMF_PRONE) {
            maxs[2] = 30;
        } else if (cg_pmove.ps->playerStateFlags & PMF_DUCKED) {
            maxs[2] = bg_crouchMaxsZ;
        }
        CG_TraceCapsule(&trace, cg_pmove.ps->psOrigin, mins, maxs, cg_pmove.ps->psOrigin, cg_pmove.ps->psClientNum, cg_pmove.traceMask);
        if (trace.startsolid || trace.allsolid) {
            if (cg_entities[trace.entityNum].currentValid && cg_entities[trace.entityNum].currentState.eType == ET_VEHICLE_PUSH) {
                vec3_t dir;
                vec3_t velDir;
                float speed;

                dir[0] = cg_pmove.ps->psOrigin[0] - cg_entities[trace.entityNum].lerpOrigin[0];
                dir[1] = cg_pmove.ps->psOrigin[1] - cg_entities[trace.entityNum].lerpOrigin[1];
                dir[2] = cg_pmove.ps->psOrigin[2] - cg_entities[trace.entityNum].lerpOrigin[2];
                VectorNormalize(dir);
                speed = VectorNormalize2(cg_pmove.ps->velocity, velDir);
                dir[2] = 0;
                if (speed < 1.0f || velDir[1] * dir[1] + velDir[0] * dir[0] > 0.8f) {
                    pushEnt = &cg_entities[trace.entityNum];
                    pushEnt->predictionCollisionActive = qtrue;
                    if (!(cg_pmove.ps->playerStateFlags & PMF_PRONE) && speed < 1.0f) {
                        cg_pmove.ps->velocity[0] = dir[0] * 200;
                        cg_pmove.ps->velocity[1] = dir[1] * 200;
                        cg_pmove.ps->velocity[2] = 0;
                        cg_pmove.ps->pmTime = 200;
                        cg_pmove.ps->playerStateFlags |= PMF_NO_GROUNDFRICTION;
                    }
                }
            }
        }

        Pmove(&cg_pmove);

        if (pushEnt) {
            pushEnt->predictionCollisionActive = qfalse;
        }

        // add push trigger movement effects
        CG_TouchTriggerPrediction();

        moved = qtrue;
    }

    cg.currentWeaponInfo = (weaponInfo_t *)BG_GetInfoForWeapon(cg.predictedPlayerState.currentWeapon);

    if (cg_showmiss.integer > 1) {
        CG_Printf("[%i : %i] ", cg_pmove.command.commandTime, cg.time);
    }

    if (!moved) {
        if (cg_showmiss.integer) {
            CG_Printf("no prediction run\n");
        }
        return;
    }

    // adjust for the movement of the groundentity
    CG_AdjustPositionForMover(cg.predictedPlayerState.psOrigin, cg.predictedPlayerState.groundEntityNum, cg.physicsTime, cg.time, cg.predictedPlayerState.psOrigin, deltaAngles);

    // fire events and other transition triggered things
    CG_TransitionPlayerState(&cg.predictedPlayerState, &oldPlayerState);
}
