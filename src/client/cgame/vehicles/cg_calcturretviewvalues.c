// Source: uo_cgame_mp_x86.dll 0x30041550..0x30041a2d
//
// CG_CalcTurretViewValues — update the mounted-turret camera from the followed
// entity's tag_player transform. CG_CalcViewValues calls it at the turret view
// dispatch point; it clamps the view to the turret's published arcs, feeds the
// view-angle delta to the engine, runs the turret sway and places the eye.
//
// The unit is compiled with /Op (every float assignment and int-to-float
// conversion is stored) and /GS. The turret publishes arcmax[0] in +0xd8 and
// arcmax[1], arcmin[0], arcmin[1] in +0x5c..+0x64 (G_UpdateTurretClientAiming).

#include <stdlib.h>
#include <string.h>

#include "../client_recovered.h"
#include "../globals.h"
#include "math/vector_macros.h"

#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))
#define SHORT2ANGLE(x) ((x) * (360.0f / 65536))
#define crandom() (2.0f * (rand() / 32768.0f) - 1.0f)

#define TURRET_VIEW_FLAGS (EF_FORCE_PRONE | EF_FORCE_CROUCH)
#define TURRET_SWAY_SCALE 2.0f
#define TURRET_KICK_PERIOD 100
#define TURRET_KICK_HALF_PERIOD 50
#define TURRET_KICK_SCALE (-0.5f)


void CG_CalcTurretViewValues(void)
{
    centity_t *cent;
    DObj *dobj;
    DObjSkelMat mat;
    DObjSkelMat tagMat; /* first lookup only, as the Mac body's separate matrix */
    vec2_t arcMax;
    vec2_t arcMin;
    vec3_t delta;
    vec3_t angles;
    playerState_t ps;
    int i;
    int phase;
    float frac;

    if (!(cg.predictedPlayerState.entityStateFlags & TURRET_VIEW_FLAGS)) {
        return;
    }
    if (cg.predictedPlayerState.viewLockedEntityNum == ENTITYNUM_NONE) {
        return;
    }

    cent = &cg_entities[cg.predictedPlayerState.viewLockedEntityNum];
    dobj = trap_GetDObj(cent->currentState.number);
    if (!dobj) {
        return;
    }

    if (!CG_DObjGetWorldTagMatrix(cent, dobj, "tag_player", &tagMat)) {
        Com_Error(ERR_DROP, cg_turretMissingTagPlayerError);
    }

    CG_CalcEntityLerpPositions(cent);

    arcMax[0] = LerpAngle(cent->currentState.clientInfoLeanFraction, cent->nextState.clientInfoLeanFraction, cg.frameInterpolation);
    arcMax[1] = LerpAngle(cent->currentState.loopedFxForward[0], cent->nextState.loopedFxForward[0], cg.frameInterpolation);
    arcMin[0] = LerpAngle(cent->currentState.loopedFxForward[1], cent->nextState.loopedFxForward[1], cg.frameInterpolation);
    arcMin[1] = LerpAngle(cent->currentState.loopedFxForward[2], cent->nextState.loopedFxForward[2], cg.frameInterpolation);

    for (i = 0; i < 2; i++) {
        delta[i] = AngleSubtract(cg.refdefViewAngles[i], cent->lerpAngles[i]);
        if (delta[i] > arcMax[i]) {
            cg.refdefViewAngles[i] = arcMax[i] + cent->lerpAngles[i];
        } else if (delta[i] < arcMin[i]) {
            cg.refdefViewAngles[i] = cent->lerpAngles[i] + arcMin[i];
        }
    }

    angles[0] = SHORT2ANGLE(cg.predictedPlayerState.deltaAngles[0]);
    angles[1] = SHORT2ANGLE(cg.predictedPlayerState.deltaAngles[1]);
    angles[2] = SHORT2ANGLE(cg.predictedPlayerState.deltaAngles[2]);
    VectorSubtract(cg.refdefViewAngles, angles, angles);
    AnglesSubtract(angles, cg.adsViewErrorAngles, angles);
    trap_SetViewAngles(angles);

    memcpy(&ps, &cg.predictedPlayerState, sizeof(ps));
    ps.currentWeapon = BG_GetWeaponIndexForName("thompson_MP");
    BG_CalculateWeaponPosition_Sway(&ps, cg_turretViewSwayPreviousViewAngles, cg_turretViewSwayOffset, cg_turretViewSwayViewAngles, TURRET_SWAY_SCALE, cg.frametime);

    phase = cg.time % TURRET_KICK_PERIOD;
    if (phase > TURRET_KICK_HALF_PERIOD) {
        phase = TURRET_KICK_PERIOD - phase;
    }
    frac = phase / (float)TURRET_KICK_HALF_PERIOD;

    if (!CG_DObjGetWorldTagMatrix(cent, dobj, "tag_player", &mat)) {
        return;
    }

    mat.origin[2] -= cg.predictedPlayerState.viewHeightCurrent;
    VectorCopy(mat.origin, cg.refdef.vieworg);

    VectorClear(delta);
    if ((cg.snap->ps.entityStateFlags & EF_FIRING) && !cent->currentState.hudTagMask) {
        float *fwd = mat.axis[0];

        VectorMA(delta, frac * TURRET_KICK_SCALE, fwd, delta);
    }
    /* The two block-scoped forward-axis pointers reproduce retail's operand
     * order in the kick and first sway VectorMA lanes and in the first arc
     * clamp add (F9). */
    {
        float *fwd = mat.axis[0];

        VectorMA(delta, cg_turretViewSwayOffset[0], fwd, delta);
    }
    VectorMA(delta, cg_turretViewSwayOffset[1], mat.axis[1], delta);
    VectorMA(delta, -cg_turretViewSwayOffset[2], mat.axis[2], delta);
    VectorAdd(mat.origin, delta, cg.refdef.vieworg);

    if ((cg.snap->ps.entityStateFlags & EF_FIRING) && !cent->currentState.hudTagMask) {
        cg.refdefViewAngles[0] += crandom() * BG_GetInfoForWeapon(cent->currentState.weapon)->vertViewJitter;
        cg.refdefViewAngles[1] += crandom() * BG_GetInfoForWeapon(cent->currentState.weapon)->horizViewJitter;
    }
}
