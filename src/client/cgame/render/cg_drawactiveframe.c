// Source: uo_cgame_mp_x86.dll 0x30042160..0x30042a01
//
// CG_DrawActiveFrame — vmMain command 4 frame driver (Q3 cg_view.c shape). It
// installs the frame clocks, refreshes every registered cvar, pumps snapshots,
// predicts the local player, builds/submits the scene, and finally draws the
// active stereo view. LTCG inlines CG_UpdateCvars (0x2b260),
// CG_AddLagometerFrameInfo (0x18a10) and both CG_DrawInformation(qfalse)
// calls (0x2a530, the force-free half at 0x42249 and 0x427ec).

#include "../client_recovered.h"
#include "../globals.h"

enum {
    STEREO_RIGHT = 2,
    CMD_BACKUP = 128
};

#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])

void CG_DrawActiveFrame(int serverTime, int stereoView, qboolean demoPlayback, int lockedViewFace, int lockedViewSize, qboolean drawFrame)
{
    int i;
    qboolean renderClientViewport;
    float zoomSensitivity;
    vec3_t viewAngleOffset;

    /* A stereo-right render reuses the prediction/physics delta established by
     * the first eye. */
    if (stereoView != STEREO_RIGHT) {
        cg.oldTime = cg.time;
    }

    cg.demoPlayback = demoPlayback;
    cg.time = serverTime;
    bg.time = serverTime;
    cg.lockedViewFace = lockedViewFace;
    cg.lockedViewSize = lockedViewSize;

    if (stereoView != STEREO_RIGHT) {
        cg.frametime = cg.time - cg.oldTime;
        if (cg.frametime < 0) {
            cg.frametime = 0;
            cg.oldTime = cg.time;
        }
        CG_AddLagometerFrameInfo();
    }
    bg.frameTime = cg.frametime;

    // update cvars
    CG_UpdateCvars();

    // if we are only updating the screen as a loading
    // pump, do that now
    if (cg.infoScreenText[0]) {
        if (drawFrame) {
            CG_DrawInformation(qfalse);
        }
        return;
    }

    // clear all the render lists
    trap_R_ClearScene();

    // set up cg.snap and possibly cg.nextSnap
    CG_ProcessSnapshots();

    if (!drawFrame) {
        return;
    }

    // if we haven't received any snapshots yet, all
    // we can draw is the information screen
    if (!cg.snap || (cg.snap->snapFlags & SNAPFLAG_NOT_ACTIVE)) {
        CG_DrawInformation(qfalse);
        return;
    }

    if (cl_serverloadmap.string[0] && cg_serverloadgametype.string[0]) {
        usercmd_t oldestCmd;
        int cmdNum;

        cmdNum = trap_GetCurrentCmdNumber() - CMD_BACKUP + 1;
        trap_GetUserCmd(cmdNum, &oldestCmd);
        if (oldestCmd.commandTime > cg.snap->ps.commandTime && oldestCmd.commandTime <= cg.time) {
            CG_DrawInformation(qtrue);
            return;
        }
    }

    if (cg_serverloadwaiting.integer) {
        trap_Cvar_Set("cl_serverloadwaiting", g_str_zero);
    }
    if (cg_norender.integer) {
        return;
    }

    cg.clientFrame++;

    // this counter will be bumped for every valid scene we generate
    CG_PredictPlayerState();

    /* Each arm stores the sway fields itself; only the final duration store is
     * shared (0x3004253b). */
    if (!cg.snap->ps.motionState.shellshock.index) {
        cg.shellShockSwayParams = &cgs.shellshocks[0];
        cg.shellShockSwayStartTime = cg.shellShockStartTime;
        cg.shellShockSwayDuration = cg.shellShockDuration;
    } else {
        cg.shellShockSwayParams = &cgs.shellshocks[cg.snap->ps.motionState.shellshock.index];
        cg.shellShockSwayStartTime = cg.snap->ps.motionState.shellshock.time;
        cg.shellShockSwayDuration = cg.snap->ps.motionState.shellshock.duration;
    }
    CG_UpdateShellShock(cg.shellShockSwayStartTime, cg.shellShockSwayParams, cg.shellShockSwayDuration);

    // decide on third person view
    cg.renderingThirdPerson = cg_thirdPerson.integer || cg.nextSnap->ps.pmType >= PM_TYPE_DEAD;

    if (cg.nextSnap->ps.playerStateFlags & PSF_ACTIVE_PLAYER) {
        CG_KickAngles();
    } else {
        VectorClear(cg.viewKickVel);
        VectorClear(cg.viewKickAngles);
    }

    // build cg.refdef
    renderClientViewport = CG_CalcViewValues();

    if (!cg.lockedViewFace) {
        CG_ShakeCamera();
        AnglesToAxis(cg.refdefViewAngles, cg.refdef.viewaxis);
        CG_PerturbCamera();
    }

    CG_DrawSkyBoxPortal();
    trap_FX_AdjustTime(cg.time);
    trap_FX_AdjustCamera(&cg.refdef);

    // build the render lists
    updateTestFX();
    CG_AddPacketEntities();
    CG_AddMarks();
    CG_AddLocalEntities();
    if (!renderClientViewport) {
        CG_AddViewWeapon(&cg.predictedPlayerState);
    }
    CG_AddFlameChunks();

    trap_FX_AddScheduledEffects();
    cg.refdef.time = cg.time;

    if (cg_weaponSelect.integer < 0 || cg_weaponSelect.integer > BG_GetNumWeapons()) {
        CG_Printf("WARNING: Invalid cg_weaponSelect setting %i (out of range 0 - %i)\n", cg_weaponSelect.integer, BG_GetNumWeapons());
        for (i = WEAPSLOT_PRIMARY; i <= WEAPSLOT_LAST_DROPPABLE; i++) {
            if (cg.predictedPlayerState.weaponSlots[i]) {
                trap_Cvar_Set("cg_weaponSelect", va("%i", cg.predictedPlayerState.weaponSlots[i]));
            }
        }
        trap_Cvar_Set("cg_weaponSelect", g_str_zero);
    }

    zoomSensitivity = cg.zoomSensitivity;
    if (cg.shellshockMouseSensitivityScale != 0.0f) {
        zoomSensitivity *= cg.shellshockMouseSensitivityScale;
    }

    VectorAdd(cg.adsViewErrorAngles, cg.viewKickAngles, viewAngleOffset);

    trap_SetUserCmdAimValues(viewAngleOffset);
    trap_SetUserCmdValue(cg_weaponSelect.integer, zoomSensitivity);
    trap_SetClientLerpOrigin(cg.refdef.vieworg[0], cg.refdef.vieworg[1], cg.refdef.vieworg[2]);

    // actually issue the rendering calls
    CG_DrawActive(stereoView);

    trap_MSS_SetListener(cg.snap->ps.psClientNum, cg.refdef.vieworg, cg.refdef.viewaxis);
    trap_MSS_UpdateLoopingSounds();

    if (cg_stats.integer) {
        CG_Printf("cg.clientFrame:%i\n", cg.clientFrame);
    }
}
