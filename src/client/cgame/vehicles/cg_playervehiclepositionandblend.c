// Source: uo_cgame_mp_x86.dll 0x30032fe0..0x30033b68
//
// CG_PlayerVehiclePositionAndBlend -- blend a mounted rider's seat animation
// and place the rider on the vehicle's seat tag.  Same shape as the matched game
// twin G_PlayerVehiclePositionAndBlend (game 0x4c8e0): seat/type branches own
// the animation side effects, then the tag axes are copied once before the
// angle calls and the nine origin updates.  The cgame copy lerps the lean from
// the vehicle's current/next leanf, scales the blend rate by the frame time,
// checks the rider's turret animation inside each branch, and skips the local
// player's own seat in first person.  Rider in EBX (LTCG).

#include <math.h>
#include "../client_recovered.h"
#include "../globals.h"


enum {
    CG_VEH_POS_DRIVER = 1,
    CG_VEH_POS_GUNNER = 2,
    CG_VEH_POS_PASSENGER = 3,
    CG_VEH_POS_COUNT = 7
};

#define CG_VEH_LEAN_YAW_LIMIT 60.0f
#define CG_VEH_BLEND_MSEC 1000.0f

qboolean CG_PlayerVehiclePositionAndBlend(centity_t *rider)
{
    int clientNum;
    centity_t *vehicle;
    clientInfo_t *ci;
    int vehiclePosition;
    DObj *obj;
    const char *tagName;
    const float *tagOffset;
    DObjSkelMat tagMatrix;
    axis_t axis;
    XAnimTree *animTree;
    scr_anim_t rootAnim, topAnim, centerAnim, leanAnim;
    XAnim *anims;
    int topCount, childCount, childIndex;
    float delta, blendRate, centerWeight;
    float leanWeight, lean;

    if (rider->currentState.vehicleEntityNum < MAX_CLIENTS || rider->currentState.vehicleEntityNum == ENTITYNUM_NONE)
        return qfalse;

    vehiclePosition = rider->currentState.vehicleAnimState & VEHICLE_ANIM_STATE_POS_MASK;
    if (vehiclePosition <= 0 || vehiclePosition >= CG_VEH_POS_COUNT)
        return qfalse;

    clientNum = rider->currentState.clientNum;
    ci = &bgs.clientinfo[clientNum];
    if (!ci->infoValid)
        return qfalse;

    vehicle = &cg_entities[rider->currentState.vehicleEntityNum];
    if (!vehicle->currentValid)
        return qfalse;

    if (vehicle->currentState.vehicleType == VEHICLE_TYPE_4_WHEEL
        && (vehiclePosition == CG_VEH_POS_DRIVER || vehiclePosition == CG_VEH_POS_PASSENGER)) {
        lean = LerpAngle(vehicle->currentState.leanf, vehicle->nextState.leanf, cg.frameInterpolation);

        if (ci->legsAnimWord && ci->legsAnimation && (ci->legsAnimation->flags & BG_ANIM_ENTRY_TURRET)) {
            animTree = ci->animTree;

            anims = bgs.animationTable.animTreeHandle;
            rootAnim.treeIndex = Scr_GetAnimsIndex(anims);
            rootAnim.animIndex = (uint16_t)(ci->legsAnimWord & ~ANIM_TOGGLEBIT);
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
            topCount = trap_XAnimGetNumChildren(rootAnim);
            if (topCount == 0)
                Com_Error(ERR_DROP, "\x15Player anim '%s' has no children", trap_XAnimGetAnimName(rootAnim));
            childIndex = topCount / 2;
            topAnim = trap_XAnimGetChildAt(rootAnim, childIndex);
            childCount = trap_XAnimGetNumChildren(topAnim);
            if (childCount == 0)
                Com_Error(ERR_DROP, "\x15Player anim '%s' has no children", trap_XAnimGetAnimName(topAnim));
            childIndex = childCount / 2;
            centerAnim = trap_XAnimGetChildAt(topAnim, childIndex);
            if (lean > 0.0f) {
                const float scaled = lean / CG_VEH_LEAN_YAW_LIMIT;
                leanWeight = scaled < 1.0f ? scaled : 1.0f;
                childIndex = childCount - 1;
                leanAnim = trap_XAnimGetChildAt(topAnim, childIndex);
            } else if (lean < 0.0f) {
                leanWeight = fabs(lean) / CG_VEH_LEAN_YAW_LIMIT < 1.0 ? fabs(lean) / CG_VEH_LEAN_YAW_LIMIT : 1.0;
                childIndex = 0;
                leanAnim = trap_XAnimGetChildAt(topAnim, childIndex);
            } else {
                leanWeight = 0.0f;
                leanAnim = trap_XAnimGetChildAt(topAnim, 0);
            }
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);

            centerWeight = 1.0f - leanWeight;
            delta = (float)fabs(trap_XAnimGetWeight(animTree, centerAnim) - centerWeight);
            blendRate = delta * (CG_VEH_BLEND_MSEC / cg.frametime);
            trap_XAnimSetGoalWeight(animTree, centerAnim, centerWeight, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
            if (leanWeight != 0.0f) {
                delta = (float)fabs(trap_XAnimGetWeight(animTree, leanAnim) - leanWeight);
                blendRate = delta * (CG_VEH_BLEND_MSEC / cg.frametime);
                trap_XAnimSetGoalWeight(animTree, leanAnim, leanWeight, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
            }
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, 1.0f, 1.0f, 0, 0);
            delta = (float)fabs(trap_XAnimGetWeight(animTree, topAnim) - 1.0f);
            blendRate = delta * (CG_VEH_BLEND_MSEC / cg.frametime);
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
        }
    } else if (vehicle->currentState.vehicleType == VEHICLE_TYPE_4_WHEEL && vehiclePosition == CG_VEH_POS_GUNNER) {
        if (ci->legsAnimWord && ci->legsAnimation && (ci->legsAnimation->flags & BG_ANIM_ENTRY_TURRET)) {
            animTree = ci->animTree;

            anims = bgs.animationTable.animTreeHandle;
            rootAnim.treeIndex = Scr_GetAnimsIndex(anims);
            rootAnim.animIndex = (uint16_t)(ci->legsAnimWord & ~ANIM_TOGGLEBIT);
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
            topCount = trap_XAnimGetNumChildren(rootAnim);
            if (topCount == 0)
                Com_Error(ERR_DROP, "\x15Player anim '%s' has no children", trap_XAnimGetAnimName(rootAnim));
            childIndex = topCount / 2;
            topAnim = trap_XAnimGetChildAt(rootAnim, childIndex);
            childCount = trap_XAnimGetNumChildren(topAnim);
            if (childCount == 0)
                Com_Error(ERR_DROP, "\x15Player anim '%s' has no children", trap_XAnimGetAnimName(topAnim));
            childIndex = childCount / 2;
            centerAnim = trap_XAnimGetChildAt(topAnim, childIndex);
            trap_XAnimSetGoalWeight(animTree, centerAnim, 1.0f, 1.0f, 1.0f, 0, 0);
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
            delta = (float)fabs(trap_XAnimGetWeight(animTree, centerAnim) - 1.0f);
            blendRate = delta * (CG_VEH_BLEND_MSEC / cg.frametime);
            trap_XAnimSetGoalWeight(animTree, centerAnim, 1.0f, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, 1.0f, 1.0f, 0, 0);
            delta = (float)fabs(trap_XAnimGetWeight(animTree, topAnim) - 1.0f);
            blendRate = delta * (CG_VEH_BLEND_MSEC / cg.frametime);
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
        }
    } else if (vehicle->currentState.vehicleType == VEHICLE_TYPE_ARTILLERY) {
        if (ci->legsAnimWord && ci->legsAnimation && (ci->legsAnimation->flags & BG_ANIM_ENTRY_TURRET)) {
            animTree = ci->animTree;

            anims = bgs.animationTable.animTreeHandle;
            rootAnim.treeIndex = Scr_GetAnimsIndex(anims);
            rootAnim.animIndex = (uint16_t)(ci->legsAnimWord & ~ANIM_TOGGLEBIT);
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
            topCount = trap_XAnimGetNumChildren(rootAnim);
            if (topCount == 0)
                Com_Error(ERR_DROP, "\x15Player anim '%s' has no children", trap_XAnimGetAnimName(rootAnim));
            childIndex = topCount / 2;
            topAnim = trap_XAnimGetChildAt(rootAnim, childIndex);
            childCount = trap_XAnimGetNumChildren(topAnim);
            if (childCount == 0)
                Com_Error(ERR_DROP, "\x15Player anim '%s' has no children", trap_XAnimGetAnimName(topAnim));
            childIndex = childCount / 2;
            centerAnim = trap_XAnimGetChildAt(topAnim, childIndex);
            trap_XAnimSetGoalWeight(animTree, centerAnim, 1.0f, 1.0f, 1.0f, 0, 0);
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
            delta = (float)fabs(trap_XAnimGetWeight(animTree, centerAnim) - 1.0f);
            blendRate = delta * (CG_VEH_BLEND_MSEC / cg.frametime);
            trap_XAnimSetGoalWeight(animTree, centerAnim, 1.0f, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, 1.0f, 1.0f, 0, 0);
            delta = (float)fabs(trap_XAnimGetWeight(animTree, topAnim) - 1.0f);
            blendRate = delta * (CG_VEH_BLEND_MSEC / cg.frametime);
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
        }
    } else if (vehicle->currentState.vehicleType == VEHICLE_TYPE_TANK && vehiclePosition == CG_VEH_POS_GUNNER) {
        if (ci->legsAnimWord && ci->legsAnimation && (ci->legsAnimation->flags & BG_ANIM_ENTRY_TURRET)) {
            animTree = ci->animTree;

            anims = bgs.animationTable.animTreeHandle;
            rootAnim.treeIndex = Scr_GetAnimsIndex(anims);
            rootAnim.animIndex = (uint16_t)(ci->legsAnimWord & ~ANIM_TOGGLEBIT);
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
            topCount = trap_XAnimGetNumChildren(rootAnim);
            if (topCount == 0)
                Com_Error(ERR_DROP, "\x15Player anim '%s' has no children", trap_XAnimGetAnimName(rootAnim));
            childIndex = topCount / 2;
            topAnim = trap_XAnimGetChildAt(rootAnim, childIndex);
            childCount = trap_XAnimGetNumChildren(topAnim);
            if (childCount == 0)
                Com_Error(ERR_DROP, "\x15Player anim '%s' has no children", trap_XAnimGetAnimName(topAnim));
            childIndex = childCount / 2;
            centerAnim = trap_XAnimGetChildAt(topAnim, childIndex);
            trap_XAnimSetGoalWeight(animTree, centerAnim, 1.0f, 1.0f, 1.0f, 0, 0);
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
            delta = (float)fabs(trap_XAnimGetWeight(animTree, centerAnim) - 1.0f);
            blendRate = delta * (CG_VEH_BLEND_MSEC / cg.frametime);
            trap_XAnimSetGoalWeight(animTree, centerAnim, 1.0f, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, 1.0f, 1.0f, 0, 0);
            delta = (float)fabs(trap_XAnimGetWeight(animTree, topAnim) - 1.0f);
            blendRate = delta * (CG_VEH_BLEND_MSEC / cg.frametime);
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
        }
    }

    /* The local player's own seat is drawn from the view in first person. */
    switch (vehicle->currentState.vehicleType) {
    case VEHICLE_TYPE_4_WHEEL:
        if (clientNum == cg.snap->ps.psClientNum && !cg.renderingThirdPerson) {
            if ((rider->currentState.vehicleAnimState & VEHICLE_ANIM_STATE_POS_MASK) == CG_VEH_POS_GUNNER
                || (rider->currentState.vehicleAnimState & VEHICLE_ANIM_STATE_POS_MASK) == CG_VEH_POS_PASSENGER)
                return qfalse;
            if (cg.predictedPlayerState.adsFraction == 0.0f)
                return qfalse;
        }
        break;
    case VEHICLE_TYPE_TANK:
        if ((rider->currentState.vehicleAnimState & VEHICLE_ANIM_STATE_POS_MASK) == CG_VEH_POS_DRIVER)
            return qfalse;
        if ((rider->currentState.vehicleAnimState & VEHICLE_ANIM_STATE_POS_MASK) == CG_VEH_POS_GUNNER
            && clientNum == cg.snap->ps.psClientNum && !cg.renderingThirdPerson)
            return qfalse;
        break;
    }

    obj = trap_GetDObj(vehicle->currentState.number);
    if (!obj)
        return qfalse;

    tagName = BG_GetVehiclePosTag(rider->currentState.vehicleAnimState & VEHICLE_ANIM_STATE_POS_MASK);
    if (!CG_DObjGetWorldTagMatrix(vehicle, obj, tagName, &tagMatrix)) {
        Com_Printf("WARNING: aborting player positioning on turret since '%s' does not exist\n", tagName);
        return qfalse;
    }

    axis[0][0] = tagMatrix.axis[0][0];
    axis[0][1] = tagMatrix.axis[0][1];
    axis[0][2] = tagMatrix.axis[0][2];
    axis[1][0] = tagMatrix.axis[1][0];
    axis[1][1] = tagMatrix.axis[1][1];
    axis[1][2] = tagMatrix.axis[1][2];
    axis[2][0] = tagMatrix.axis[2][0];
    axis[2][1] = tagMatrix.axis[2][1];
    axis[2][2] = tagMatrix.axis[2][2];
    AxisToAngles(axis, rider->lerpAngles);
    AxisToAngles(axis, ci->turretOverrideAngles);

    rider->lerpOrigin[0] = tagMatrix.origin[0];
    rider->lerpOrigin[1] = tagMatrix.origin[1];
    rider->lerpOrigin[2] = tagMatrix.origin[2];

    tagOffset = BG_GetVehiclePosOffset((vehicle_type_t)vehicle->currentState.vehicleType,
                                       rider->currentState.vehicleAnimState & VEHICLE_ANIM_STATE_POS_MASK);
    rider->lerpOrigin[0] += tagMatrix.axis[0][0] * tagOffset[0];
    rider->lerpOrigin[1] += tagMatrix.axis[0][1] * tagOffset[0];
    rider->lerpOrigin[2] += tagMatrix.axis[0][2] * tagOffset[0];
    rider->lerpOrigin[0] += tagMatrix.axis[1][0] * tagOffset[1];
    rider->lerpOrigin[1] += tagMatrix.axis[1][1] * tagOffset[1];
    rider->lerpOrigin[2] += tagMatrix.axis[1][2] * tagOffset[1];
    rider->lerpOrigin[0] += tagMatrix.axis[2][0] * tagOffset[2];
    rider->lerpOrigin[1] += tagMatrix.axis[2][1] * tagOffset[2];
    rider->lerpOrigin[2] += tagMatrix.axis[2][2] * tagOffset[2];
    return qtrue;
}
