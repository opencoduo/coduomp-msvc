// Source: uo_cgame_mp_x86.dll 0x30033b70..0x300343d4
//
// CG_PlayerTurretPositionAndBlend (0x30033b70): position a player manning a
// turret. The player's legs animation selects a two-level XAnim blend tree
// whose children are weighted by the turret's tag_weapon yaw and the player's
// height along the turret up axis; the root delta then places the player.
// Same algorithm as the matched game body G_PlayerTurretPositionAndBlend
// (game 0x2dbb0), reading the client-side centity and DObj instead.
// Strings: "tag_weapon" 0x30079a7c, "tag_aim" 0x300772e0, the two warnings
// 0x30079a28 / 0x300799d8, "Player anim '%s' has no children" 0x30079ad4.

#include <math.h>
#include "../client_recovered.h"
#include "../globals.h"


#define TURRET_POSITION_BLEND_MSEC 1000.0f
#define TURRET_TRACE_CONTENTS 0x2810011
#define TURRET_DEBUGANIM_FREEZE 5

void CG_PlayerTurretPositionAndBlend(centity_t *cent)
{
    int selectedTopIndex, topChildCount, childCount;
    int previousChildIndex, childIndex;
    clientInfo_t *ci;
    centity_t *turret;
    DObj *obj;
    const weaponInfo_t *weaponInfo;
    float turretYaw, targetForwardOffset, previousDeltaZ, previousSecondWeight;
    float yaw, selectedSecondWeight, blendFrames, selectedWeight;
    vec2_t deltaRotation;
    vec3_t deltaTranslation;
    matrix43_t turretAxis;
    float tagForwardOffset;
    matrix43_t yawTransform, combinedAxis;
    const DObjSkelMat *weaponTagMatrix;
    XAnimTree *animTree;
    XAnim *anims;
    scr_anim_t rootAnim, selectedFirstChildAnim, selectedSecondChildAnim, selectedAnim;
    vec3_t viewDelta, traceStart, traceEnd;
    trace_t trace;
    float weightDelta;

    if (cent->currentState.vehicleEntityNum < MAX_CLIENTS || cent->currentState.vehicleEntityNum == ENTITYNUM_NONE) {
        return;
    }

    ci = &bgs.clientinfo[cent->currentState.clientNum];
    if (!ci->infoValid) {
        return;
    }
    if (ci->legsAnimWord == 0 || ci->legsAnimation == NULL || (ci->legsAnimation->flags & BG_ANIM_ENTRY_TURRET) == 0) {
        return;
    }

    turret = &cg_entities[cent->currentState.vehicleEntityNum];
    if (!turret->currentValid) {
        return;
    }

    obj = trap_GetDObj(turret->currentState.number);
    if (obj == NULL) {
        return;
    }

    weaponTagMatrix = CG_DObjGetLocalTagMatrix(obj, "tag_weapon", turret);
    if (weaponTagMatrix == NULL) {
        Com_Printf("WARNING: aborting player positioning on turret since 'tag_weapon' does not exist\n");
        return;
    }

    weaponInfo = BG_GetInfoForWeapon(turret->currentState.weapon);
    animTree = ci->animTree;
    anims = bgs.animationTable.animTreeHandle;
    rootAnim.treeIndex = Scr_GetAnimsIndex(anims);
    rootAnim.animIndex = (uint16_t)(ci->legsAnimWord & ~ANIM_TOGGLEBIT);
    turretYaw = vectosignedyaw(weaponTagMatrix->axis[0]);

    AnglesToAxis(turret->lerpAngles, turretAxis.axis);
    turretAxis.origin[0] = turret->lerpOrigin[0];
    turretAxis.origin[1] = turret->lerpOrigin[1];
    turretAxis.origin[2] = turret->lerpOrigin[2];

    viewDelta[0] = cent->lerpOrigin[0] - turretAxis.origin[0];
    viewDelta[1] = cent->lerpOrigin[1] - turretAxis.origin[1];
    viewDelta[2] = cent->lerpOrigin[2] - turretAxis.origin[2];
    tagForwardOffset = (float)((turretAxis.axis[2][1] * viewDelta[1] + turretAxis.axis[2][2] * viewDelta[2]) +
                               turretAxis.axis[2][0] * viewDelta[0]);
    targetForwardOffset = tagForwardOffset - weaponTagMatrix->origin[2];

    trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
    topChildCount = trap_XAnimGetNumChildren(rootAnim);
    previousDeltaZ = 0.0f;
    previousSecondWeight = 0.0f;
    previousChildIndex = 0;
    selectedSecondChildAnim.animIndex = 0;
    selectedSecondChildAnim.treeIndex = 0;
    if (topChildCount == 0) {
        Com_Error(ERR_DROP, "\x15Player anim '%s' has no children", trap_XAnimGetAnimName(rootAnim));
    }

    selectedTopIndex = 0;
    do {
        selectedAnim = trap_XAnimGetChildAt(rootAnim, selectedTopIndex);
        trap_XAnimSetGoalWeight(animTree, selectedAnim, 1.0f, 1.0f, 1.0f, 0, 0);
        childCount = trap_XAnimGetNumChildren(selectedAnim);
        if (childCount == 0) {
            Com_Error(ERR_DROP, "\x15Player anim '%s' has no children", trap_XAnimGetAnimName(selectedAnim));
        }

        selectedSecondWeight = (float)childCount * 0.5f - turretYaw / weaponInfo->animHorRotateInc;
        if (selectedSecondWeight < 0.0f) {
            selectedSecondWeight = 0.0f;
        } else if (selectedSecondWeight >= (float)(childCount - 1)) {
            selectedSecondWeight = (float)(childCount - 1);
        }
        childIndex = (int)selectedSecondWeight;
        selectedSecondWeight -= (float)childIndex;
        selectedFirstChildAnim = trap_XAnimGetChildAt(selectedAnim, childIndex);
        trap_XAnimSetGoalWeight(animTree, selectedFirstChildAnim, 1.0f - selectedSecondWeight, 1.0f, 1.0f, 0, 0);
        if (selectedSecondWeight != 0.0f) {
            selectedSecondChildAnim = trap_XAnimGetChildAt(selectedAnim, childIndex + 1);
            trap_XAnimSetGoalWeight(animTree, selectedSecondChildAnim, selectedSecondWeight, 1.0f, 1.0f, 0, 0);
        }

        trap_XAnimCalcAbsDelta(animTree, selectedAnim, deltaRotation, deltaTranslation);
        if (deltaTranslation[2] >= targetForwardOffset) {
            break;
        }
        previousDeltaZ = deltaTranslation[2];
        previousChildIndex = childIndex;
        previousSecondWeight = selectedSecondWeight;
        ++selectedTopIndex;
    } while (selectedTopIndex < topChildCount);

    trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
    weightDelta = (float)fabs(trap_XAnimGetWeight(animTree, selectedFirstChildAnim) - (1.0f - selectedSecondWeight));
    blendFrames = weightDelta * (TURRET_POSITION_BLEND_MSEC / cg.frametime);
    trap_XAnimSetGoalWeight(animTree, selectedFirstChildAnim, 1.0f - selectedSecondWeight,
                            blendFrames > 0.0f ? 1.0f / blendFrames : 0.0f, 1.0f, 0, 0);
    if (selectedSecondWeight != 0.0f) {
        weightDelta = (float)fabs(trap_XAnimGetWeight(animTree, selectedSecondChildAnim) - selectedSecondWeight);
        blendFrames = weightDelta * (TURRET_POSITION_BLEND_MSEC / cg.frametime);
        trap_XAnimSetGoalWeight(animTree, selectedSecondChildAnim, selectedSecondWeight,
                                blendFrames > 0.0f ? 1.0f / blendFrames : 0.0f, 1.0f, 0, 0);
    }

    if (selectedTopIndex == 0 || selectedTopIndex == topChildCount) {
        if (CG_DObjGetLocalTagMatrix(obj, "tag_aim", turret) == NULL) {
            Com_Printf("WARNING: aborting player positioning on turret since 'tag_aim' does not exist\n");
            return;
        }
        weightDelta = (float)fabs(trap_XAnimGetWeight(animTree, selectedAnim) - 1.0f);
        blendFrames = weightDelta * (TURRET_POSITION_BLEND_MSEC / cg.frametime);
        trap_XAnimSetGoalWeight(animTree, selectedAnim, 1.0f,
                                blendFrames > 0.0f ? 1.0f / blendFrames : 0.0f, 1.0f, 0, 0);
    } else {
        selectedWeight = (targetForwardOffset - previousDeltaZ) / (deltaTranslation[2] - previousDeltaZ);

        weightDelta = (float)fabs(trap_XAnimGetWeight(animTree, selectedAnim) - selectedWeight);
        blendFrames = weightDelta * (TURRET_POSITION_BLEND_MSEC / cg.frametime);
        trap_XAnimSetGoalWeight(animTree, selectedAnim, selectedWeight,
                                blendFrames > 0.0f ? 1.0f / blendFrames : 0.0f, 1.0f, 0, 0);
        selectedAnim = trap_XAnimGetChildAt(rootAnim, selectedTopIndex - 1);
        weightDelta = (float)fabs(trap_XAnimGetWeight(animTree, selectedAnim) - (1.0f - selectedWeight));
        blendFrames = weightDelta * (TURRET_POSITION_BLEND_MSEC / cg.frametime);
        trap_XAnimSetGoalWeight(animTree, selectedAnim, 1.0f - selectedWeight,
                                blendFrames > 0.0f ? 1.0f / blendFrames : 0.0f, 1.0f, 0, 0);
        selectedFirstChildAnim = trap_XAnimGetChildAt(selectedAnim, previousChildIndex);
        weightDelta = (float)fabs(trap_XAnimGetWeight(animTree, selectedFirstChildAnim) - (1.0f - previousSecondWeight));
        blendFrames = weightDelta * (TURRET_POSITION_BLEND_MSEC / cg.frametime);
        trap_XAnimSetGoalWeight(animTree, selectedFirstChildAnim, 1.0f - previousSecondWeight,
                                blendFrames > 0.0f ? 1.0f / blendFrames : 0.0f, 1.0f, 0, 0);
        if (previousSecondWeight != 0.0f) {
            selectedSecondChildAnim = trap_XAnimGetChildAt(selectedAnim, previousChildIndex + 1);
            weightDelta = (float)fabs(trap_XAnimGetWeight(animTree, selectedSecondChildAnim) - previousSecondWeight);
            blendFrames = weightDelta * (TURRET_POSITION_BLEND_MSEC / cg.frametime);
            trap_XAnimSetGoalWeight(animTree, selectedSecondChildAnim, previousSecondWeight,
                                    blendFrames > 0.0f ? 1.0f / blendFrames : 0.0f, 1.0f, 0, 0);
        }
    }

    trap_XAnimCalcAbsDelta(animTree, rootAnim, deltaRotation, deltaTranslation);
    VectorAngleMultiply(deltaTranslation, turretYaw);

    yawTransform.origin[0] = deltaTranslation[0] + weaponTagMatrix->origin[0];
    yawTransform.origin[1] = deltaTranslation[1] + weaponTagMatrix->origin[1];
    yawTransform.origin[2] = tagForwardOffset;
    yaw = RotationToYaw(deltaRotation) + turretYaw;
    YawToAxis(yaw, yawTransform.axis);
    MatrixMultiply43(&yawTransform, &turretAxis, &combinedAxis);
    AxisToAngles(combinedAxis.axis, cent->lerpAngles);

    if (cg_debuganims.integer == TURRET_DEBUGANIM_FREEZE) {
        return;
    }

    cent->lerpOrigin[0] = combinedAxis.origin[0];
    cent->lerpOrigin[1] = combinedAxis.origin[1];
    cent->lerpOrigin[2] = combinedAxis.origin[2];

    /* Trace from turret height toward the proposed player position. */
    traceStart[0] = cent->lerpOrigin[0];
    traceStart[1] = cent->lerpOrigin[1];
    traceStart[2] = cent->lerpOrigin[2];
    traceEnd[0] = cent->lerpOrigin[0];
    traceEnd[1] = cent->lerpOrigin[1];
    traceEnd[2] = cent->lerpOrigin[2];
    traceStart[2] = turret->lerpOrigin[2];
    CG_Trace(&trace, traceStart, NULL, NULL, traceEnd, cent->currentState.number, TURRET_TRACE_CONTENTS);
    if (trace.fraction < 1.0f) {
        cent->lerpOrigin[2] = trace.endpos[2];
    }
}
