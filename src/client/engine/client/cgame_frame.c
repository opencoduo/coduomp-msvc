#ifndef CGAME_FRAME_C_DECLS
#define CGAME_FRAME_C_DECLS
#include "reference_client_crt.h"
#include "cgame.h"

#include "cinematic.h"
#include "console.h"
#include "../animation/xanim_pool.h"
#include "../math/vector_math.h"
#include "../platform/crt_boundary.h"
#include "qcommon/q_string.h"
#include "../renderer/renderer_api.h"
#include "../sound/sound_system.h"
#include "../system_platform.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CL_MAXPACKETS_MAX_VALUE 100
#define CL_MAXPACKETS_MAX_TEXT "100"

enum {
    CL_CONNECTIONLESS_SEQUENCE = -1,
    CL_PACKET_SEQUENCE_BYTES = 4,
    CL_KEY_MOVE_MAX = 127,
    CL_TIMEOUT_GRACE_COUNT = 5,
    CL_MILLISECONDS_PER_SECOND = 1000,
    CL_TIME_NUDGE_MIN_MSEC = -30,
    CL_TIME_NUDGE_MAX_MSEC = 30,
    CL_TIMEDEMO_FRAME_MSEC = 50,
    CL_EXTRAPOLATION_MARGIN_MSEC = 5,
    CL_TIME_DELTA_FAST_THRESHOLD_MSEC = 100,
    CL_TIME_DELTA_RESET_THRESHOLD_MSEC = 500,
    CL_TIME_DELTA_EXTRAPOLATION_CORRECTION_MSEC = 2,
    CL_AVIDEMO_MIN_FRAME_MSEC = 1,
    /* Original CL_CmdButtons leaves buttons bit 7 unused. */
    CL_WBUTTON_FLAME_DAMAGE = PM_WBUTTON_0,
    CL_WBUTTON_SHELLSHOCK_SCREEN_BLUR = PM_WBUTTON_WALK
};

#define CL_AVIDEMO_MSEC_PER_SECOND 1000.0f
#define CL_TIMEGRAPH_FRAME_SCALE 0.25f
#define CL_KEY_MOVE_SCALE ((float)CL_KEY_MOVE_MAX)
#define CL_VIEW_PITCH_LIMIT 90.0f /* exact 0x42b40000 */
#define CL_ANGLE_TO_SHORT_SCALE \
    182.04444885253906f /* exact 0x43360b61, 65536 / 360 */
#define CL_MSEC_TO_SECONDS \
    0.0010000000474974513f /* exact 0x3a83126f */
/* Declarations for objects defined in a later piece of this file. */
extern clientActive_t cl;
extern cvar_t *cl_paused;
extern cvar_t *sv_paused;
extern cvar_t *com_timescale;
extern uint32_t old_com_frameTime;
extern uint32_t frame_msec;

#endif /* CGAME_FRAME_C_DECLS */

#if !defined(CGAME_FRAME_C_PIECE) || CGAME_FRAME_C_PIECE == 1

/* cl_baseColorCodes (.rdata 0x0058ebd8) is defined at the top of the cl_cgame unit, in
 * cgame_syscalls.c. */
extern const vec4_t cl_baseColorCodes[8];

/* Source: CoDUOMP.exe 0x0040c210..0x0040c316.
 * Name and joystick-axis mapping: exact same-module Mac symbol
 * CL_JoystickMove. Retail rounds every int-to-float conversion and the angle
 * speed through binary32 slots (0x0040c23c, 0x0040c26b), the float-consistency
 * code shape. */

/* Source: CoDUOMP.exe 0x00405510..0x00405524.
 * Evidence: repaired function record.
 * Name: exact same-module Mac symbol CL_GameCommand. */
qboolean CL_GameCommand(void)
{
    if (cgvm == NULL)
        return qfalse;

    return (qboolean)VM_Call(cgvm, CGVM_CONSOLE_COMMAND);
}

/* Source: CoDUOMP.exe 0x00405530..0x00405552.
 * Name: exact same-module Mac symbol CL_CGameRendering. Win32 carries
 * stereoView in EDX and drawFrame in EAX; the cgame command itself proves all
 * six semantic frame arguments. */
void CL_CGameRendering(int32_t stereoView, qboolean drawFrame)
{
    (void)VM_Call(cgvm, CGVM_DRAW_ACTIVE_FRAME, cl.serverTime, stereoView, clc.demoPlayback, 0, 0, drawFrame);
}

/* Source: CoDUOMP.exe 0x00405560..0x00405697.
 * Name: exact same-module Mac symbol CL_AdjustTimeDelta. The extra positive-
 * delta adjustment uses the previous snapshot server time captured by the
 * snapshot parser; its unsigned 500-ms comparison is preserved explicitly. */
void CL_AdjustTimeDelta(void)
{
    int32_t newDelta;
    int32_t deltaDelta;

    cl.newSnapshots = qfalse;
    if (clc.demoPlayback != qfalse) {
        return;
    }

    newDelta =
        (int32_t)((uint32_t)cl.snap.serverTime -
                  (uint32_t)cls.realtime);
    deltaDelta =
        (int32_t)((uint32_t)newDelta - (uint32_t)cl.serverTimeDelta);

    if (deltaDelta > 0) {
        const int32_t snapshotAdvance =
            (int32_t)((uint32_t)cl.snap.serverTime -
                      (uint32_t)cl.previousSnapshotServerTime);
        if ((uint32_t)snapshotAdvance <=
            CL_TIME_DELTA_RESET_THRESHOLD_MSEC) {
            deltaDelta =
                (int32_t)((uint32_t)deltaDelta -
                          (uint32_t)snapshotAdvance);
            if (deltaDelta < 0) {
                deltaDelta = 0;
            }
            if (snapshotAdvance == 0) {
                cl.serverTimeDelta = newDelta;
                cl.oldServerTime = cl.snap.serverTime;
                cl.serverTime = cl.snap.serverTime;
            }
        }
    } else {
        deltaDelta = (int32_t)(0u - (uint32_t)deltaDelta);
    }

    if (deltaDelta > CL_TIME_DELTA_RESET_THRESHOLD_MSEC) {
        cl.serverTimeDelta = newDelta;
        cl.oldServerTime = cl.snap.serverTime;
        cl.serverTime = cl.snap.serverTime;
        if (cl_showTimeDelta->integer != 0) {
            Com_Printf("<RESET> ");
        }
    } else if (deltaDelta > CL_TIME_DELTA_FAST_THRESHOLD_MSEC) {
        int32_t deltaSum;
        if (cl_showTimeDelta->integer != 0) {
            Com_Printf("<FAST> ");
        }
        deltaSum =
            (int32_t)((uint32_t)cl.serverTimeDelta + (uint32_t)newDelta);
        cl.serverTimeDelta = deltaSum >> 1;
    } else if (com_timescale->value == 0.0f ||
               com_timescale->value == 1.0f) {
        if (cl.extrapolatedSnapshot != qfalse) {
            cl.extrapolatedSnapshot = qfalse;
            cl.serverTimeDelta =
                (int32_t)((uint32_t)cl.serverTimeDelta -
                          CL_TIME_DELTA_EXTRAPOLATION_CORRECTION_MSEC);
        } else {
            cl.serverTimeDelta =
                (int32_t)((uint32_t)cl.serverTimeDelta + 1u);
        }
    }

    if (cl_showTimeDelta->integer != 0) {
        Com_Printf("%i ", cl.serverTimeDelta);
    }
}

/* Source: CoDUOMP.exe 0x004056a0..0x00405703.
 * Name: exact same-module Mac symbol CL_FirstSnapshot. */
void CL_FirstSnapshot(void)
{
    int32_t initialTimeDelta;

    if ((cl.snap.snapFlags & SNAPFLAG_NOT_ACTIVE) != 0) {
        return;
    }

    initialTimeDelta =
        (int32_t)((uint32_t)cl.snap.serverTime -
                  (uint32_t)cls.realtime);
    cls.state = CA_ACTIVE;
    cl.serverTimeDelta = initialTimeDelta;
    cl.oldServerTime = cl.snap.serverTime;
    clc.timeDemoBaseTime = cl.snap.serverTime;

    if (cl_activeAction->string[0] != '\0') {
        Cbuf_AddText(cl_activeAction->string);
        Cbuf_AddText("\n");
        Cvar_Set("activeAction", "");
    }
}

/* Source: CoDUOMP.exe 0x00405710..0x00405762.
 * Name: exact same-module Mac symbol CL_TimeDemoLogBaseName. */
char *CL_TimeDemoLogBaseName(void)
{
    char *baseName;
    char *extension;
    char *cursor;
    char *result;

    extension = NULL;
    baseName = cl.mapBspName;
    for (cursor = cl.mapBspName; *cursor != '\0'; ++cursor) {
        if (*cursor == '/' || *cursor == '\\') {
            baseName = cursor + 1;
            extension = NULL;
        } else if (*cursor == '.') {
            extension = cursor;
        }
    }

    if (extension == NULL) {
        return baseName;
    }

    result = va("%s", baseName);
    result[extension - baseName] = '\0';
    return result;
}

/* Source: CoDUOMP.exe 0x00405770..0x00405835.
 * Name: exact same-module Mac symbol CL_UpdateTimeDemo. */
void CL_UpdateTimeDemo(void)
{
    uint32_t now;

    if (clc.timeDemoLogFile == 0) {
        const int32_t mode = Cvar_VariableIntegerValue("r_mode");
        const char *path =
            va("demos/timedemo_%s_mode_%i.csv",
               CL_TimeDemoLogBaseName(), mode);
        clc.timeDemoLogFile = FS_FOpenFileWrite(path);
    }

    now = Sys_Milliseconds();
    if (clc.timeDemoStartTime == 0) {
        clc.timeDemoStartTime = now;
    } else {
        FS_Printf(clc.timeDemoLogFile, "%i,%i\n",
                  clc.timeDemoFrameCount,
                  (int32_t)(now - clc.timeDemoPreviousFrameTime));
    }

    clc.timeDemoFrameCount =
        (int32_t)((uint32_t)clc.timeDemoFrameCount + 1u);
    clc.timeDemoPreviousFrameTime = now;
    cl.serverTime =
        (int32_t)((uint32_t)clc.timeDemoBaseTime +
                  (uint32_t)clc.timeDemoFrameCount *
                      CL_TIMEDEMO_FRAME_MSEC);
}

/* Source: CoDUOMP.exe 0x00405840..0x00405a01.
 * Name: exact same-module Mac symbol CL_SetCGameTime. */
void CL_SetCGameTime(void)
{
    if (cls.state != CA_ACTIVE) {
        if (cls.state != CA_PRIMED) {
            return;
        }

        if (clc.demoPlayback != qfalse) {
            if (clc.demoFirstFrameSkipped == qfalse) {
                clc.demoFirstFrameSkipped = qtrue;
                return;
            }
            CL_ReadDemoMessage();
        }

        if (cl.newSnapshots != qfalse) {
            cl.newSnapshots = qfalse;
            CL_FirstSnapshot();
        }
        if (cls.state != CA_ACTIVE) {
            return;
        }
    }

    if (cl.snap.valid == qfalse) {
        Com_Error(ERR_DROP,
                  "\x15" "CL_SetCGameTime: !cl.snap.valid");
    }

    if (sv_paused->integer != 0 && cl_paused->integer != 0 &&
        com_sv_running->integer != 0) {
        return;
    }

    if (cl.snap.serverTime < cl.oldFrameServerTime) {
        if (Q_stricmp(cls.serverName, "localhost") == 0) {
            CL_FirstSnapshot();
        } else {
            Com_Error(ERR_DROP,
                      "\x15" "cl.snap.serverTime < "
                      "cl.oldFrameServerTime");
        }
    }
    cl.oldFrameServerTime = cl.snap.serverTime;

    if (clc.demoPlayback == qfalse || cl_freezeDemo->integer == 0) {
        int32_t timeNudge = cl_timeNudge->integer;
        if (timeNudge < CL_TIME_NUDGE_MIN_MSEC) {
            timeNudge = CL_TIME_NUDGE_MIN_MSEC;
        } else if (timeNudge > CL_TIME_NUDGE_MAX_MSEC) {
            timeNudge = CL_TIME_NUDGE_MAX_MSEC;
        }

        /* Retail 0x0040595e stores and retests cl.serverTime itself. */
        cl.serverTime = cls.realtime + cl.serverTimeDelta - timeNudge;
        if (cl.serverTime < cl.oldServerTime) {
            cl.serverTime = cl.oldServerTime;
        }
        cl.oldServerTime = cl.serverTime;

        if (cls.realtime + cl.serverTimeDelta >= cl.snap.serverTime - CL_EXTRAPOLATION_MARGIN_MSEC) {
            cl.extrapolatedSnapshot = qtrue;
        }
    }

    if (cl.newSnapshots != qfalse) {
        CL_AdjustTimeDelta();
    }

    if (clc.demoPlayback == qfalse) {
        return;
    }
    if (cl_timedemo->integer != 0) {
        CL_UpdateTimeDemo();
    }

    while (cl.serverTime >= cl.snap.serverTime) {
        CL_ReadDemoMessage();
        if (cls.state != CA_ACTIVE) {
            return;
        }
    }
}

/* Source: CoDUOMP.exe 0x00405a10..0x00405a3e.
 * Evidence: repaired function record.
 * Name: exact same-module Mac symbol CL_DrawString. */
void CL_DrawString(int32_t x, int32_t y, const char *text,
                   int32_t mode, int32_t charWidth,
                   int32_t charHeight, int32_t textStyle)
{
    if (cgvm != NULL) {
        (void)VM_Call(cgvm, CGVM_DRAW_SCALED, x, y, (intptr_t)text, mode, charWidth, charHeight, textStyle);
    }
}

/* Source: CoDUOMP.exe 0x00405a40..0x00405a68.
 * Evidence: repaired function record.
 * Name and argument order: exact same-module Mac symbol CL_SaveCgameState
 * (PowerPC r3=buffer, r4=bufferSize forwarded to SaveFogState). */
int32_t CL_SaveCgameState(uint8_t *buffer, int32_t bufferSize)
{
    const int32_t fogStateBytes =
        re.SaveFogState(buffer, (uint32_t)bufferSize);
    const int32_t cgameStateBytes = (int32_t)VM_Call(cgvm, CGVM_SAVE_STATE, (intptr_t)(buffer + fogStateBytes), (int32_t)((uint32_t)bufferSize - (uint32_t)fogStateBytes));
    return (int32_t)((uint32_t)fogStateBytes +
                     (uint32_t)cgameStateBytes);
}

/* Source: CoDUOMP.exe 0x00405a70..0x00405a98.
 * Name and argument order: exact same-module Mac symbol CL_RestoreCgameState
 * (PowerPC r3=buffer, r4=bufferSize forwarded to RestoreFogState). */
int32_t CL_RestoreCgameState(uint8_t *buffer, int32_t bufferSize)
{
    const int32_t fogStateBytes =
        re.RestoreFogState(buffer, (uint32_t)bufferSize);
    const int32_t cgameStateBytes = (int32_t)VM_Call(cgvm, CGVM_RESTORE_STATE, (intptr_t)(buffer + fogStateBytes), (int32_t)((uint32_t)bufferSize - (uint32_t)fogStateBytes));
    return (int32_t)((uint32_t)fogStateBytes +
                     (uint32_t)cgameStateBytes);
}

/* Source: CoDUOMP.exe 0x00405aa0..0x00405b44.
 * Name and argument order: same-module Mac symbol CL_LookupColor and PowerPC
 * r3=colorCode/r4=color entry state. */
void CL_LookupColor(uint8_t colorCode, vec4_t color)
{
    uint32_t index;

    index = (uint8_t)ColorIndex(colorCode);
    if (index < 8) {
        color[0] = cl_baseColorCodes[index][0];
        color[1] = cl_baseColorCodes[index][1];
        color[2] = cl_baseColorCodes[index][2];
        color[3] = cl_baseColorCodes[index][3];
        return;
    }

    switch (colorCode) {
    case '8':
        color[0] = cl.teamColorAllies[0];
        color[1] = cl.teamColorAllies[1];
        color[2] = cl.teamColorAllies[2];
        color[3] = cl.teamColorAllies[3];
        break;
    case '9':
        color[0] = cl.teamColorAxis[0];
        color[1] = cl.teamColorAxis[1];
        color[2] = cl.teamColorAxis[2];
        color[3] = cl.teamColorAxis[3];
        break;
    default:
        color[0] = 1.0f;
        color[1] = 1.0f;
        color[2] = 1.0f;
        color[3] = 1.0f;
        break;
    }
}

/* Source: CoDUOMP.exe 0x00405b50..0x00405caa.
 * Name and argument order: same-module Mac symbol CL_UpdateColorInternal and
 * PowerPC r3=cvarName/r4=color entry state. */
void CL_UpdateColorInternal(const char *cvarName, vec4_t color)
{
    int i;
    char value[MAX_STRING_CHARS];
    cvar_t *cvar = Cvar_FindVar(cvarName);

    if (cvar != NULL) {
        strncpy(value, cvar->string, sizeof(value) - 1);
        value[sizeof(value) - 1] = '\0';
    } else {
        value[0] = '\0';
    }

    if (value[0] != '\0') {
        (void)sscanf(value, "%f %f %f", &color[0], &color[1], &color[2]);
    } else {
        color[0] = 1.0f;
        color[1] = 1.0f;
        color[2] = 1.0f;
    }
    color[3] = 1.0f;

    for (i = 0; i < 3; i++)
        color[i] = color[i] < 0.0f ? 0.0f : (color[i] > 1.0f ? 1.0f : color[i]);
}

/* Source: CoDUOMP.exe 0x00405cb0..0x00405cf1.
 * Name: exact same-module Mac symbol CL_UpdateColor. The Windows optimizer
 * inlines RB_UpdateColor's two RB_UpdateColorInternal calls. */
void CL_UpdateColor(void)
{
    CL_UpdateColorInternal("g_TeamColor_Allies", cl.teamColorAllies);
    CL_UpdateColorInternal("g_TeamColor_Axis", cl.teamColorAxis);
    RB_UpdateColor(cl.teamColorAllies, cl.teamColorAxis);
}

#endif

#if !defined(CGAME_FRAME_C_PIECE) || CGAME_FRAME_C_PIECE == 2
/* The cl_input unit's common group, in name-key order: cl_stance 0x04e1cbc0, cl_goStandJumpTime, cl_stanceTemp,
 * cl_yawspeed 0x04e1cbcc, Quake 3 cl_input.c's old_com_frameTime 0x04e1cbd8, cl_bypassMouseInput, frame_msec
 * 0x04e1cbe0, cl_viewPitchCompensate, cl_pitchspeed, cl_run 0x04e1cbec, cl_anglespeedkey, cl_viewYawCompensate
 * 0x04e1cbf8. CL_CreateNewCommands owns both frame times; the key accumulators and mouse scaling
 * consume the current command-frame duration. */
cvar_t *cl_stance;
cvar_t *cl_goStandJumpTime;
cvar_t *cl_stanceTemp;
cvar_t *cl_yawspeed;
uint32_t old_com_frameTime;
cvar_t *cl_bypassMouseInput;
uint32_t frame_msec;
cvar_t *cl_viewPitchCompensate;
cvar_t *cl_pitchspeed;
cvar_t *cl_run;
cvar_t *cl_anglespeedkey;
cvar_t *cl_viewYawCompensate;
/* Quake 3 cl_input.c's cl_upspeed/cl_forwardspeed/cl_sidespeed, declared there but never registered or read (no
 * cvar strings in CoD 1 or UO): retail's unreferenced cl_input words 0x04e1cbd0 (cl_upspeed, key 375),
 * 0x04e1cbd4 (cl_sidespeed, 422) and 0x04e1cbf0 (cl_forwardspeed, 878). */
cvar_t *cl_upspeed;
cvar_t *cl_forwardspeed;
cvar_t *cl_sidespeed;

/* Source: CoDUOMP.exe 0x0040b680..0x0040b6fc.
 * Name and accumulator semantics: exact same-module Mac symbol CL_KeyState. */
float CL_KeyState(clKeyButton_t *button)
{
    int32_t elapsedMsec =
        button->accumulatedMsec;
    float fraction;
    button->accumulatedMsec = 0;

    if (button->active != qfalse) {
        if (button->downtime == 0) {
            elapsedMsec = com_frameTime;
        } else {
            elapsedMsec += com_frameTime - button->downtime;
        }
        button->downtime = com_frameTime;
    }

    /* The fraction stays live through the caller's angle or movement scale;
     * there is no binary32 return boundary before those operations. */
    fraction = (float)elapsedMsec / frame_msec;
    if (fraction < 0.0f)
        return 0.0f;
    if (fraction > 1.0f)
        return 1.0f;
    return fraction;
}
#endif

#if !defined(CGAME_FRAME_C_PIECE) || CGAME_FRAME_C_PIECE == 3
/* Source: CoDUOMP.exe 0x0040be90..0x0040bf3d.
 * Name and input mapping: exact same-module Mac symbol CL_AdjustAngles. */
void CL_AdjustAngles(void)
{
    float frameAngleSpeed;

    frameAngleSpeed = cls.frameTime;
    if (kb[KB_SPEED].active)
        frameAngleSpeed *= cl_anglespeedkey->value;
    frameAngleSpeed *= CL_MSEC_TO_SECONDS;

    /* The frame speed above has its own float store. */
    if (kb[KB_STRAFE].active == qfalse) {
        cl.inputState.viewAngles[1] -= frameAngleSpeed * (cl_yawspeed->value * CL_KeyState(&kb[KB_RIGHT]));
        cl.inputState.viewAngles[1] += frameAngleSpeed * (cl_yawspeed->value * CL_KeyState(&kb[KB_LEFT]));
    }

    cl.inputState.viewAngles[0] -= frameAngleSpeed * cl_pitchspeed->value * CL_KeyState(&kb[KB_LOOKUP]);
    cl.inputState.viewAngles[0] += frameAngleSpeed * cl_pitchspeed->value * CL_KeyState(&kb[KB_LOOKDOWN]);
}

/* Source: CoDUOMP.exe 0x0040bf40..0x0040c175.
 * Name and movement/button construction: exact same-module Mac symbol
 * CL_KeyMove. */
void CL_KeyMove(usercmd_t *command)
{
    enum {
        CL_STANCE_STAND = 0,
        CL_STANCE_CROUCH = 1,
        CL_STANCE_PRONE = 2
    };

    int32_t forwardMove;
    int32_t rightMove;
    int32_t upMove;
    pmType_t pmType;
    uint32_t entityFlags;

    if (kb[KB_PRONE].active || kb[KB_DOWN].active) {
        if (kb[KB_PRONE].active)
            command->wbuttons = (command->wbuttons & ~PM_WBUTTON_STANCE_MASK) | PM_WBUTTON_PRONE;
        else
            command->wbuttons = (command->wbuttons & ~PM_WBUTTON_STANCE_MASK) | PM_WBUTTON_CROUCH;
        command->wbuttons |= PM_WBUTTON_STANCE_LATCH;
    } else {
        switch (cl_stance->integer) {
        case CL_STANCE_CROUCH:
            command->wbuttons = (command->wbuttons & ~PM_WBUTTON_STANCE_MASK) | PM_WBUTTON_CROUCH;
            break;
        case CL_STANCE_PRONE:
            command->wbuttons = (command->wbuttons & ~PM_WBUTTON_STANCE_MASK) | PM_WBUTTON_PRONE;
            break;
        default:
            command->wbuttons &= ~PM_WBUTTON_STANCE_MASK;
            break;
        }
        command->wbuttons &= ~PM_WBUTTON_STANCE_LATCH;
    }

    if (cl_run->integer ^ kb[KB_SPEED].active)
        command->buttons &= ~PM_BUTTON_ADS;
    else
        command->buttons |= PM_BUTTON_ADS;

    if (!kb[KB_SPRINT].active)
        command->buttons &= ~PM_BUTTON_SPRINT;
    else
        command->buttons |= PM_BUTTON_SPRINT;

    rightMove = 0;
    upMove = 0;
    if (kb[KB_STRAFE].active) {
        rightMove += (int32_t)(CL_KeyState(&kb[KB_RIGHT]) * CL_KEY_MOVE_SCALE);
        rightMove += (int32_t)(CL_KeyState(&kb[KB_LEFT]) * -CL_KEY_MOVE_SCALE);
    }
    rightMove += (int32_t)(CL_KeyState(&kb[KB_MOVERIGHT]) * CL_KEY_MOVE_SCALE);
    rightMove += (int32_t)(CL_KeyState(&kb[KB_MOVELEFT]) * -CL_KEY_MOVE_SCALE);

    pmType = cl.snap.ps.pmType;
    entityFlags = cl.snap.ps.entityStateFlags;
    if (pmType == PM_TYPE_NOCLIP || pmType == PM_TYPE_UFO ||
        ((entityFlags & EF_IN_VEHICLE) && !(entityFlags & EF_VEHICLE_ALLOW_WEAPON)) ||
        pmType == PM_TYPE_SPECTATOR)
        upMove += (int32_t)(CL_KeyState(&kb[KB_STANCEUP]) * CL_KEY_MOVE_SCALE);
    upMove += (int32_t)(CL_KeyState(&kb[KB_UP]) * CL_KEY_MOVE_SCALE);

    if (command->wbuttons & PM_WBUTTON_CROUCH) {
        if (kb[KB_DOWN].active)
            upMove += (int32_t)(CL_KeyState(&kb[KB_DOWN]) * -CL_KEY_MOVE_SCALE);
        else
            upMove -= CL_KEY_MOVE_MAX;
    } else if (command->wbuttons & PM_WBUTTON_PRONE) {
        upMove -= CL_KEY_MOVE_MAX;
    }

    forwardMove = 0;
    forwardMove += (int32_t)(CL_KeyState(&kb[KB_FORWARD]) * CL_KEY_MOVE_SCALE);
    forwardMove += (int32_t)(CL_KeyState(&kb[KB_BACK]) * -CL_KEY_MOVE_SCALE);

    if (entityFlags & EF_FORCED_STANCE_MASK)
        return;

    command->forwardmove = ClampChar(forwardMove);
    command->rightmove = ClampChar(rightMove);
    command->upmove = ClampChar(upMove);
}
#endif

#if !defined(CGAME_FRAME_C_PIECE) || CGAME_FRAME_C_PIECE == 4
#pragma optimize("p", on)
void CL_JoystickMove(usercmd_t *command)
{
    float anglespeed;

    if (!(kb[KB_SPEED].active ^ cl_run->integer)) {
        command->buttons |= PM_BUTTON_ADS;
    }

    if (kb[KB_SPEED].active != qfalse)
        anglespeed = cls.frameTime * cl_anglespeedkey->value * CL_MSEC_TO_SECONDS;
    else
        anglespeed = cls.frameTime * CL_MSEC_TO_SECONDS;

    if (kb[KB_STRAFE].active == qfalse) {
        cl.inputState.viewAngles[1] += cl.inputState.joystickAxis[0] * cl_yawspeed->value * anglespeed;
    } else {
        command->rightmove =
            ClampChar(
                (int32_t)command->rightmove +
                cl.inputState.joystickAxis[0]);
    }

    if (kb[KB_MLOOK].active != qfalse) {
        cl.inputState.viewAngles[0] += cl.inputState.joystickAxis[1] * cl_pitchspeed->value * anglespeed;
    } else {
        command->forwardmove =
            ClampChar(
                (int32_t)command->forwardmove +
                cl.inputState.joystickAxis[1]);
    }

    command->upmove =
        ClampChar(
            (int32_t)command->upmove +
            cl.inputState.joystickAxis[2]);
}

/* Source: CoDUOMP.exe 0x0040c320..0x0040c32d, recovered from an executable
 * gap. Name and return role: exact same-module Mac symbol
 * CL_IsInMatchTimeout. The client frame duration is zero while input-driven
 * view changes are suspended. */
#pragma optimize("", on)
qboolean CL_IsInMatchTimeout(void)
{
    return cls.frameTime == 0;
}

/* Source: CoDUOMP.exe 0x0040c330..0x0040c6fb.
 * Name and argument role: exact same-module Mac symbol CL_MouseMove. */
void CL_MouseMove(usercmd_t *command)
{
    enum {
        CL_PLAYERSTATE_FLAG_FOLLOW = 0x4000,
        CL_ENTITYSTATE_SCOPE_MASK = 0x6000
    };
    const float filteredMouseScale =
        0.5f; /* exact 0x3f000000, average two samples */
    const float scopeMouseXScale =
        2.5f; /* exact 0x40200000 */
    const float scopeMouseYScale =
        2.0f; /* exact x87 FADD ST0,ST0 */

    float mouseX;
    float mouseY;
    float mouseRate;
    float acceleratedSensitivity;
    float maxDelta;
    if (m_filter->integer != 0) {
        mouseX =
            (float)(cl.inputState.mouseDx[0] +
                    cl.inputState.mouseDx[1]) *
            filteredMouseScale;
        mouseY =
            (float)(cl.inputState.mouseDy[0] +
                    cl.inputState.mouseDy[1]) *
            filteredMouseScale;
    } else {
        mouseX =
            (float)cl.inputState.mouseDx[
                cl.inputState.mouseIndex];
        mouseY =
            (float)cl.inputState.mouseDy[
                cl.inputState.mouseIndex];
    }

    cl.inputState.mouseIndex ^= 1;
    cl.inputState.mouseDx[cl.inputState.mouseIndex] = 0;
    cl.inputState.mouseDy[cl.inputState.mouseIndex] = 0;

    /* Retail 0x0040c3c9 squares the vertical component first and rounds
     * the length to float before converting the frame time. */
    mouseRate = (float)coduomp_crt_sqrtl(mouseY * mouseY + mouseX * mouseX) / (float)frame_msec;
    acceleratedSensitivity = mouseRate * cl_mouseAccel->value + cl_sensitivity->value;
    /* Retail 0x0040c3f3 scales the accelerated value in its own slot. */
    acceleratedSensitivity =
        cl.inputState.userCmdSensitivityScale *
        acceleratedSensitivity;

    if (mouseRate != 0.0f &&
        cl_showMouseRate->integer != 0) {
        Com_Printf("%f : %f\n",
                   (double)mouseRate,
                   (double)acceleratedSensitivity);
    }

    if ((cl.snap.ps.playerStateFlags &
         CL_PLAYERSTATE_FLAG_FOLLOW) != 0 ||
        CL_IsInMatchTimeout()) {
        return;
    }

    if ((cl.snap.ps.entityStateFlags &
         CL_ENTITYSTATE_SCOPE_MASK) != 0) {
        mouseX *= scopeMouseXScale;
        mouseY *= scopeMouseYScale;
    } else {
        mouseX *= acceleratedSensitivity;
        mouseY *= acceleratedSensitivity;
    }

    if (mouseX == 0.0f && mouseY == 0.0f)
        return;

    if (kb[KB_STRAFE].active != qfalse) {
        command->rightmove =
            ClampChar(
                (int32_t)command->rightmove +
                (int32_t)(mouseX * m_side->value));
    } else {
        float yawDelta = mouseX * m_yaw->value;
        if (cl.inputState.shellshockMouseMaxYawSpeed !=
            0.0f) {
            maxDelta = (float)frame_msec * cl.inputState.shellshockMouseMaxYawSpeed *
                                          CL_MSEC_TO_SECONDS;
            /* Retail 0x0040c584 expands max(-limit, min(limit, delta)):
             * the upper bound applies first, including when a custom speed
             * limit makes the bounds cross. */
            yawDelta = -maxDelta > (maxDelta < yawDelta ? maxDelta : yawDelta)
                           ? -maxDelta
                           : (maxDelta < yawDelta ? maxDelta : yawDelta);
        }
        cl.inputState.viewAngles[1] -= yawDelta;
    }

    if ((kb[KB_MLOOK].active != qfalse ||
         cl_freelook->integer != 0) &&
        kb[KB_STRAFE].active == qfalse) {
        float pitchDelta = mouseY * m_pitch->value;
        if (cl.inputState.shellshockMouseMaxPitchSpeed !=
            0.0f) {
            maxDelta = (float)frame_msec * cl.inputState.shellshockMouseMaxPitchSpeed *
                                            CL_MSEC_TO_SECONDS;
            /* Retain the same upper-then-lower order as the yaw limit. */
            pitchDelta = -maxDelta > (maxDelta < pitchDelta ? maxDelta : pitchDelta)
                             ? -maxDelta
                             : (maxDelta < pitchDelta ? maxDelta : pitchDelta);
        }
        cl.inputState.viewAngles[0] += pitchDelta;
    } else {
        command->forwardmove =
            ClampChar(
                (int32_t)command->forwardmove -
                (int32_t)(mouseY * m_forward->value));
    }
}

/* Source: CoDUOMP.exe 0x0040c700..0x0040c89f.
 * Name and direct button-index mapping: exact same-module Mac symbol
 * CL_CmdButtons. */
void CL_CmdButtons(usercmd_t *command)
{
    if (kb[KB_ATTACK].active != qfalse ||
        kb[KB_ATTACK].wasPressed != qfalse) {
        command->buttons |= PM_BUTTON_FIRE;
    }
    kb[KB_ATTACK].wasPressed = qfalse;

    if (kb[KB_BUTTON1].active != qfalse ||
        kb[KB_BUTTON1].wasPressed != qfalse) {
        command->buttons |= PM_BUTTON_UI_CAPTURE;
    }
    kb[KB_BUTTON1].wasPressed = qfalse;

    if (kb[KB_DROPWEAPON].active != qfalse ||
        kb[KB_DROPWEAPON].wasPressed != qfalse) {
        command->buttons |= PM_BUTTON_DROP_WEAPON;
    }
    kb[KB_DROPWEAPON].wasPressed = qfalse;

    if (kb[KB_SPRINT].active != qfalse ||
        kb[KB_SPRINT].wasPressed != qfalse) {
        command->buttons |= PM_BUTTON_SPRINT;
    }
    kb[KB_SPRINT].wasPressed = qfalse;

    if (kb[KB_BUTTON4].active != qfalse ||
        kb[KB_BUTTON4].wasPressed != qfalse) {
        command->buttons |= PM_BUTTON_ADS;
    }
    kb[KB_BUTTON4].wasPressed = qfalse;

    if (kb[KB_MELEE].active != qfalse ||
        kb[KB_MELEE].wasPressed != qfalse) {
        command->buttons |= PM_BUTTON_MELEE;
    }
    kb[KB_MELEE].wasPressed = qfalse;

    if (kb[KB_ACTIVATE].active != qfalse ||
        kb[KB_ACTIVATE].wasPressed != qfalse) {
        command->buttons |= PM_BUTTON_ACTIVATE;
    }
    kb[KB_ACTIVATE].wasPressed = qfalse;

    if (kb[KB_BUTTON7].active != qfalse ||
        kb[KB_BUTTON7].wasPressed != qfalse) {
        command->wbuttons |= PM_WBUTTON_0;
    }
    kb[KB_BUTTON7].wasPressed = qfalse;

    if (kb[KB_BUTTON8].active != qfalse ||
        kb[KB_BUTTON8].wasPressed != qfalse) {
        command->wbuttons |= PM_WBUTTON_STANCE_LATCH;
    }
    kb[KB_BUTTON8].wasPressed = qfalse;

    if (kb[KB_BUTTON9].active != qfalse ||
        kb[KB_BUTTON9].wasPressed != qfalse) {
        command->wbuttons |= PM_WBUTTON_WALK;
    }
    kb[KB_BUTTON9].wasPressed = qfalse;

    if (kb[KB_RELOAD].active != qfalse ||
        kb[KB_RELOAD].wasPressed != qfalse) {
        command->wbuttons |= PM_WBUTTON_RELOAD;
    }
    kb[KB_RELOAD].wasPressed = qfalse;

    if (kb[KB_LEANLEFT].active != qfalse ||
        kb[KB_LEANLEFT].wasPressed != qfalse) {
        command->wbuttons |= PM_WBUTTON_LEAN_LEFT;
    }
    kb[KB_LEANLEFT].wasPressed = qfalse;

    if (kb[KB_LEANRIGHT].active != qfalse ||
        kb[KB_LEANRIGHT].wasPressed != qfalse) {
        command->wbuttons |= PM_WBUTTON_LEAN_RIGHT;
    }
    kb[KB_LEANRIGHT].wasPressed = qfalse;

    if (kb[KB_PRONE].active != qfalse ||
        kb[KB_PRONE].wasPressed != qfalse) {
        command->wbuttons |= PM_WBUTTON_PRONE;
    }
    kb[KB_PRONE].wasPressed = qfalse;

    if (cls.keyCatchers != 0 &&
        cl_bypassMouseInput->integer == 0) {
        command->buttons |= PM_BUTTON_UI_CAPTURE;
    }
    if (cl.inputState.shellshockScreenBlur != 0) {
        command->wbuttons |= CL_WBUTTON_SHELLSHOCK_SCREEN_BLUR;
    }
    if (cl.inputState.flameDamage != 0) {
        command->wbuttons |= CL_WBUTTON_FLAME_DAMAGE;
    }
}

/* Source: CoDUOMP.exe 0x0040c8a0..0x0040c8fa.
 * Name and command fields: exact same-module Mac symbol CL_FinishMove. */
void CL_FinishMove(usercmd_t *command)
{
    enum {
        CL_MAX_COMMAND_TIME_AHEAD_MSEC = 5000
    };

    int32_t i;

    command->weapon = cl.inputState.userCmdValue;
    command->commandTime = cl.serverTime - cl.snap.serverTime > CL_MAX_COMMAND_TIME_AHEAD_MSEC ? cl.snap.serverTime + CL_MAX_COMMAND_TIME_AHEAD_MSEC : cl.serverTime;

    for (i = 0; i < 3; i++)
        command->angles[i] = (int32_t)((cl.inputState.viewAngles[i] + cl.inputState.userCmdAimValues[i]) * CL_ANGLE_TO_SHORT_SCALE) & UINT16_MAX;
}

/* Source: CoDUOMP.exe 0x0040c900..0x0040cac2.
 * Name and command-building order: exact same-module Mac symbol
 * CL_CreateCmd. Cgame syscall 247 may replace the engine view angles before
 * this function runs; these are the same angles adjusted by normal client
 * input and encoded into the returned command. */
usercmd_t CL_CreateCmd(void)
{
    usercmd_t cmd;
    vec3_t oldAngles;

    oldAngles[0] = cl.inputState.viewAngles[0];
    oldAngles[1] = cl.inputState.viewAngles[1];
    oldAngles[2] = cl.inputState.viewAngles[2];

    CL_AdjustAngles();

    memset(&cmd, 0, sizeof(cmd));
    CL_CmdButtons(&cmd);
    CL_KeyMove(&cmd);
    CL_MouseMove(&cmd);
    CL_JoystickMove(&cmd);

    if (cl_viewPitchCompensate->value != 0.0f) {
        cl.inputState.viewAngles[0] += cl_viewPitchCompensate->value;
        Cvar_Set("cl_viewPitchCompensate", "0");
    }
    if (cl_viewYawCompensate->value != 0.0f) {
        cl.inputState.viewAngles[1] += cl_viewYawCompensate->value;
        Cvar_Set("cl_viewYawCompensate", "0");
    }

    if (cl.inputState.viewAngles[0] - oldAngles[0] > CL_VIEW_PITCH_LIMIT)
        cl.inputState.viewAngles[0] = oldAngles[0] + CL_VIEW_PITCH_LIMIT;
    else if (oldAngles[0] - cl.inputState.viewAngles[0] > CL_VIEW_PITCH_LIMIT)
        cl.inputState.viewAngles[0] = oldAngles[0] - CL_VIEW_PITCH_LIMIT;

    CL_FinishMove(&cmd);

    if (cl_debugMove->integer) {
        if (cl_debugMove->integer == 1)
            SCR_DebugGraph(fabs(cl.inputState.viewAngles[1] - oldAngles[1]), 0);
        if (cl_debugMove->integer == 2)
            SCR_DebugGraph(fabs(cl.inputState.viewAngles[0] - oldAngles[0]), 0);
    }

    return cmd;
}

/* Source: CoDUOMP.exe 0x0040cad0..0x0040cb55.
 * Name and returned-command assignment: exact same-module Mac symbol
 * CL_CreateNewCommands. */
void CL_CreateNewCommands(void)
{
    enum {
        CL_COMMAND_FRAME_MAX_MSEC = 200,
        CL_USERCMD_RING_MASK = CODUO_USERCMD_BACKUP_COUNT - 1
    };
    int32_t cmdNum;

    if (cls.state < CA_PRIMED)
        return;

    frame_msec =
        (uint32_t)com_frameTime -
        old_com_frameTime;
    if (frame_msec >
        CL_COMMAND_FRAME_MAX_MSEC) {
        frame_msec =
            CL_COMMAND_FRAME_MAX_MSEC;
    }
    old_com_frameTime =
        (uint32_t)com_frameTime;

    /* generate a command for this frame */
    cl.cmdNumber++;
    cmdNum = cl.cmdNumber & CL_USERCMD_RING_MASK;
    cl.cmds[cmdNum] = CL_CreateCmd();
}

/* Source: CoDUOMP.exe 0x0040cb60..0x0040cc77.
 * Name and packet-rate gates: exact same-module Mac symbol
 * CL_ReadyToSendPacket. */
qboolean CL_ReadyToSendPacket(void)
{
    enum {
        CL_DISCONNECTED_DOWNLOAD_PACKET_MSEC = 50,
        CL_CONNECTING_PACKET_MSEC = 1000,
        CL_MAXPACKETS_MIN = 15,
        CL_MAXPACKETS_MAX = CL_MAXPACKETS_MAX_VALUE,
        CL_OUT_PACKET_MASK =
            CODUO_SNAPSHOT_BACKUP_COUNT - 1,
        CL_MILLISECONDS_PER_SECOND_LOCAL = 1000
    };
    int32_t oldPacketNum;
    int32_t delta;

    if (clc.demoPlayback || cls.state == CA_CINEMATIC || cls.state == CA_LOGO)
        return qfalse;

    if (cls.staticDownload.downloadTempName[0] &&
        cls.realTime - clc.lastPacketSentTime < CL_DISCONNECTED_DOWNLOAD_PACKET_MSEC)
        return qfalse;

    if (cls.state != CA_ACTIVE && cls.state != CA_PRIMED && !cls.staticDownload.downloadTempName[0] &&
        cls.realTime - clc.lastPacketSentTime < CL_CONNECTING_PACKET_MSEC)
        return qfalse;

    if (clc.netchan.remoteAddress.type == NA_LOOPBACK)
        return qtrue;

    if (Sys_IsLANAddress(clc.netchan.remoteAddress))
        return qtrue;

    if (cl_maxpackets->integer < CL_MAXPACKETS_MIN)
        Cvar_Set("cl_maxpackets", "15");
    else if (cl_maxpackets->integer > CL_MAXPACKETS_MAX)
        Cvar_Set("cl_maxpackets", CL_MAXPACKETS_MAX_TEXT);

    oldPacketNum = (clc.netchan.outgoingSequence - 1) & CL_OUT_PACKET_MASK;
    delta = cls.realTime - cl.outPackets[oldPacketNum].sendRealTime;
    if (delta < CL_MILLISECONDS_PER_SECOND_LOCAL / cl_maxpackets->integer)
        return qfalse;

    return qtrue;
}

/* Source: CoDUOMP.exe 0x0040cc80..0x0040d0c8.
 * Name and packet format: exact same-module Mac symbol CL_WritePacket. The
 * first nine bytes remain uncompressed because they carry the client server
 * id and the two acknowledgement sequences used to decode the rest. */
void CL_WritePacket(void)
{
    enum {
        CL_CLIENT_COMMAND_BITS = 2,
        CL_CLIENT_COMMAND_RELIABLE = 2,
        CL_CLIENT_COMMAND_MOVE = 0,
        CL_CLIENT_COMMAND_MOVE_NO_DELTA = 1,
        CL_CLIENT_COMMAND_EOF = 3,
        CL_PACKET_HEADER_BYTES = 9,
        CL_MAX_PACKET_USERCMDS = 32,
        CL_PACKET_DUP_MIN = 0,
        CL_PACKET_DUP_MAX = 5,
        CL_RELIABLE_COMMAND_MASK =
            CODUO_RELIABLE_COMMAND_COUNT - 1,
        CL_USERCMD_RING_MASK =
            CODUO_USERCMD_BACKUP_COUNT - 1,
        CL_OUT_PACKET_MASK =
            CODUO_SNAPSHOT_BACKUP_COUNT - 1,
        CL_COMMAND_HASH_LENGTH = 32
    };
    msg_t message;
    uint8_t messageData[MAX_MSGLEN];
    uint8_t packetData[MAX_MSGLEN];
    usercmd_t defaultCommand;
    const usercmd_t *lastCommand;
    int32_t sequence;
    const clOutPacket_t *duplicateBasePacket;
    int32_t commandCount;
    int32_t packetSize;
    int32_t packetNum;

    if (clc.demoPlayback != qfalse ||
        cls.state == CA_CINEMATIC ||
        cls.state == CA_LOGO) {
        return;
    }

    MSG_SetDefaultUserCmd(&cl.snap.ps, &defaultCommand);
    lastCommand = &defaultCommand;
    MSG_Init(&message, messageData, sizeof(messageData));

    MSG_WriteByte(&message, cl.serverId);
    MSG_WriteLong(
        &message, clc.serverMessageSequence);
    MSG_WriteLong(
        &message, clc.serverCommandSequence);

    for (sequence = clc.reliableAcknowledge + 1; sequence <= clc.reliableSequence; sequence++) {
        MSG_WriteBits(&message, CL_CLIENT_COMMAND_RELIABLE, CL_CLIENT_COMMAND_BITS);
        MSG_WriteLong(&message, sequence);
        MSG_WriteString(&message, clc.reliableCommands[sequence & CL_RELIABLE_COMMAND_MASK]);
    }

    if (cl_packetdup->integer <
        CL_PACKET_DUP_MIN) {
        Cvar_Set("cl_packetdup", "0");
    } else if (cl_packetdup->integer >
               CL_PACKET_DUP_MAX) {
        Cvar_Set("cl_packetdup", "5");
    }

    duplicateBasePacket =
        &cl.outPackets[
            ((uint32_t)clc.netchan.outgoingSequence -
             (uint32_t)cl_packetdup->integer - 1u) &
            (uint32_t)CL_OUT_PACKET_MASK];
    commandCount = (int32_t)(
        (uint32_t)cl.cmdNumber -
        (uint32_t)duplicateBasePacket->lastCommandNumber);
    if (commandCount > CL_MAX_PACKET_USERCMDS) {
        commandCount = CL_MAX_PACKET_USERCMDS;
        Com_Printf("MAX_PACKET_USERCMDS\n");
    }

    if (commandCount >= 1) {
        uint32_t key;
        int32_t commandIndex;
        if (cl_showSend->integer != 0)
            Com_Printf("(%i)", commandCount);

        /* Retail 0x0040ce6c tail-merges the two command-id writes. */
        if (cl_nodelta->integer || !cl.snap.valid || clc.demoWaiting ||
            clc.serverMessageSequence != cl.snap.messageNum) {
            MSG_WriteBits(&message, CL_CLIENT_COMMAND_MOVE_NO_DELTA, CL_CLIENT_COMMAND_BITS);
        } else {
            MSG_WriteBits(&message, CL_CLIENT_COMMAND_MOVE, CL_CLIENT_COMMAND_BITS);
        }
        MSG_WriteByte(&message, commandCount);

        key =
            (uint32_t)clc.checksumFeed ^
            (uint32_t)clc.serverMessageSequence;
        key ^= Com_HashKey(
            clc.serverCommands[
                (uint32_t)clc.serverCommandSequence &
                (uint32_t)CL_RELIABLE_COMMAND_MASK],
            CL_COMMAND_HASH_LENGTH);

        for (commandIndex = 0;
             commandIndex < commandCount;
             ++commandIndex) {
            const int32_t commandNumber =
                (int32_t)(
                    (uint32_t)cl.cmdNumber -
                    (uint32_t)commandCount +
                    (uint32_t)commandIndex + 1u);
            const usercmd_t *const command =
                &cl.cmds[
                    (uint32_t)commandNumber &
                    (uint32_t)CL_USERCMD_RING_MASK];
            MSG_WriteDeltaUsercmdKey(
                &message, key, lastCommand, command);
            lastCommand = command;
        }
    }

    MSG_WriteBits(
        &message, CL_CLIENT_COMMAND_EOF,
        CL_CLIENT_COMMAND_BITS);

    /* Retail 0x0040cfd9 copies and compresses through message.data. */
    memcpy(packetData, message.data,
           CL_PACKET_HEADER_BYTES);
    packetSize =
        MSG_WriteBitsCompress(
            message.data + CL_PACKET_HEADER_BYTES,
            packetData + CL_PACKET_HEADER_BYTES,
            message.cursize -
                CL_PACKET_HEADER_BYTES) +
        CL_PACKET_HEADER_BYTES;

    /* Quake 3 order: realtime, command time, command number (0x0040d020). */
    packetNum = clc.netchan.outgoingSequence & CL_OUT_PACKET_MASK;
    cl.outPackets[packetNum].sendRealTime = cls.realTime;
    cl.outPackets[packetNum].lastCommandTime = lastCommand->commandTime;
    cl.outPackets[packetNum].lastCommandNumber = cl.cmdNumber;
    clc.lastPacketSentTime = cls.realTime;

    if (cl_showSend->integer != 0)
        Com_Printf("%i ", packetSize);

    CL_Netchan_Transmit(
        &clc.netchan, packetData, packetSize);
    while (clc.netchan.unsentFragments != qfalse) {
        CL_Netchan_TransmitNextFragment(
            &clc.netchan);
    }
}

/* Source: CoDUOMP.exe 0x0040d0d0..0x0040d12e.
 * Name and control flow: exact same-module Mac symbol CL_SendCmd. */
void CL_SendCmd(void)
{
    if (cls.state < CA_CONNECTED)
        return;

    if (com_sv_running->integer != 0 &&
        sv_paused->integer == 1 &&
        cl_paused->integer == 1) {
        return;
    }

    CL_CreateNewCommands();
    if (!CL_ReadyToSendPacket()) {
        if (cl_showSend->integer)
            Com_Printf(". ");
        return;
    }
    CL_WritePacket();
}
#endif

#if !defined(CGAME_FRAME_C_PIECE) || CGAME_FRAME_C_PIECE == 5
/* Source: CoDUOMP.exe 0x004131b0..0x0041338e.
 * Name and three-argument signature: exact same-module Mac symbol
 * CL_PacketEvent. */
void CL_PacketEvent(netadr_t from, msg_t *message, int32_t time)
{
    int32_t sequence;
    int32_t headerBytes;
    int32_t oldestReliableSequence;

    if (message->cursize >= CL_PACKET_SEQUENCE_BYTES) {
        memcpy(&sequence, message->data, sizeof(sequence));
        if (sequence == CL_CONNECTIONLESS_SEQUENCE) {
            CL_ConnectionlessPacket(from, message, time);
            return;
        }
    }

    if (cls.state < CA_CONNECTED)
        return;

    if (message->cursize < CL_PACKET_SEQUENCE_BYTES) {
        Com_Printf("%s: Runt packet\n", NET_AdrToString(from));
        return;
    }

    if (NET_CompareAdr(from, clc.netchan.remoteAddress) == qfalse) {
        Com_DPrintf("%s:sequenced packet without connection\n",
                    NET_AdrToString(from));
        return;
    }

    clc.lastPacketTime = cls.realTime;
    if (Netchan_Process(&clc.netchan, message) == qfalse)
        return;

    headerBytes = message->readcount;
    /* Mac CL_PacketEvent converts this dword with lwbrx (0x11ab80): the cl_main unit's LittleLong static
     * (retail 0x0040f910). */
    clc.serverMessageSequence = LittleLong(*(int32_t *)message->data);
    clc.reliableAcknowledge = MSG_ReadLong(message);

    oldestReliableSequence = (int32_t)(
        (uint32_t)clc.reliableSequence -
        (uint32_t)CODUO_RELIABLE_COMMAND_COUNT);
    if (clc.reliableAcknowledge < oldestReliableSequence) {
        clc.reliableAcknowledge = clc.reliableSequence;
        return;
    }

    CL_Netchan_Decode(
        message->data + message->readcount,
        message->cursize - message->readcount);
    CL_ParseServerMessage(message);

    if (clc.demoRecording != qfalse &&
        clc.demoWaiting == qfalse) {
        CL_WriteDemoMessage(message, headerBytes);
    }
}

/* Source: CoDUOMP.exe 0x00413390..0x00413414.
 * Name and timeout-count behavior: exact same-module Mac symbol
 * CL_CheckTimeout. The client tolerates five consecutive expired frames
 * before dropping the connection. */
void CL_CheckTimeout(void)
{
    if ((!cl_paused->integer || !sv_paused->integer)
        && cls.state >= CA_CONNECTED && cls.state != CA_CINEMATIC && cls.state != CA_LOGO
        && cls.realTime - clc.lastPacketTime > cl_timeout->value * CL_MILLISECONDS_PER_SECOND) {
        if (++cl.timeoutCount > CL_TIMEOUT_GRACE_COUNT) /* timeoutcount saves debugger */
            Com_Error(ERR_DROP, "EXE_ERR_SERVER_TIMEOUT");
    } else {
        cl.timeoutCount = 0;
    }
}
#endif

#if !defined(CGAME_FRAME_C_PIECE) || CGAME_FRAME_C_PIECE == 6
/* Source: CoDUOMP.exe 0x004137c0..0x00413810.
 * Name and userinfo command: exact same-module Mac symbol CL_CheckUserinfo. */
void CL_CheckUserinfo(void)
{
    if (cls.state < CA_CHALLENGING ||
        cl_paused->integer != 0 ||
        (cvar_modifiedFlags & CVAR_USERINFO) == 0) {
        return;
    }

    cvar_modifiedFlags &= ~((uint32_t)CVAR_USERINFO);
    CL_AddReliableCommand(
        va("userinfo \"%s\"",
           Cvar_InfoString(CVAR_USERINFO)));
}

/* Source: CoDUOMP.exe 0x00413820..0x0041386b.
 * Name and cvar values: exact same-module Mac symbol
 * CL_UpdateInGameState. */
void CL_UpdateInGameState(void)
{
    if (cls.state == CA_ACTIVE) {
        if (cl_ingame->integer == 0)
            (void)Cvar_Set("cl_ingame", "1");
        return;
    }

    if (cl_ingame->integer != 0)
        (void)Cvar_Set("cl_ingame", "0");
}

/* Source: CoDUOMP.exe 0x00413870..0x00413a97.
 * Name and argument roles: exact same-module Mac symbol CL_Frame. Win32
 * carries the scaled frame duration in EAX and receives the real duration as
 * its sole stack argument. */
void CL_Frame(int32_t msec, int32_t realMsec)
{
    if (com_cl_running->integer == 0)
        return;

    if (cls.state == CA_ACTIVE &&
        cl_executeString->string[0] != '\0') {
        Cmd_ExecuteString(cl_executeString->string);
        Cvar_Set("cl_executeString", "");
    }

    CL_UpdateColor();
    XAnimSetUser(XANIM_USER_CLIENT);

    if (cls.cdDialogRequested != qfalse) {
        cls.cdDialogRequested = qfalse;
        (void)VM_Call(uivm, UIVM_SET_ACTIVE_MENU, UI_MENU_NEED_CD);
    } else if (cls.state == CA_DISCONNECTED &&
               (cls.keyCatchers & KEYCATCH_UI) == 0 &&
               com_sv_running->integer == 0) {
        MSS_StopSounds(MSS_STOP_ALL_SOUNDS);
        (void)VM_Call(uivm, UIVM_SET_ACTIVE_MENU, UI_MENU_MAIN);
    }

    if (cl_avidemo->integer != 0 && msec != 0) {
        if (cls.state == CA_ACTIVE ||
            cl_forceavidemo->integer != 0) {
            if (cl_avidemo->integer > 0) {
                Cbuf_ExecuteText(EXEC_NOW, "screenshot silent\n");
            } else {
                Cbuf_ExecuteText(EXEC_NOW, "screenshotjpeg silent\n");
            }
        }

        /* fixed time for next frame; retail applies it even when no
         * screenshot is taken (0x00413950..0x00413985) */
        msec = (int32_t)(
            (CL_AVIDEMO_MSEC_PER_SECOND /
             fabsf((float)cl_avidemo->integer)) *
            com_timescale->value);
        if (msec == 0)
            msec = CL_AVIDEMO_MIN_FRAME_MSEC;
    }

    CL_ChangeReliableCommand();

    cls.realFrametime = realMsec;
    cls.frameTime = msec;
    cls.realTime += cls.realFrametime;
    cls.realtime += cls.frameTime;

    if (cl_timegraph->integer != 0) {
        SCR_DebugGraph(
            (float)realMsec * CL_TIMEGRAPH_FRAME_SCALE, 0);
    }

    CL_CheckUserinfo();
    CL_CheckTimeout();
    if ((cls.state == CA_CONNECTED &&
         clc.wwwDownloadActive != qfalse) ||
        cls.wwwDownloadDisconnected != 0) {
        CL_WWWDownload();
    }
    CL_PlayVoiceChat();
    CL_SendCmd();
    CL_CheckForResend();
    CL_SetCGameTime();
    CL_UpdateInGameState();
    SCR_UpdateScreen();
    MSS_Update();
    SCR_RunCinematic();
    Con_RunConsole();

    cls.frameCount++;
}
#endif

#if !defined(CGAME_FRAME_C_PIECE) || CGAME_FRAME_C_PIECE == 7
/* Source: CoDUOMP.exe 0x00413ef0..0x00413f32.
 * Name: exact same-module Mac symbol CL_ScaledMilliseconds. The x87 FILD in
 * the Windows image treats the wrapping millisecond count as a signed dword. */
int32_t CL_ScaledMilliseconds(void)
{
    return (int32_t)((int32_t)Sys_Milliseconds() * com_timescale->value);
}
#endif
