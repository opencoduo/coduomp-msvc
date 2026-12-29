#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawTankPositionStatus (0x30031f70) — owner draw CG_OD_BONE_TAG
 * (same-module Mac symbol). CG_DrawTankBody's sibling that also requires bit
 * `position` of the vehicle's hudTagMask (the caller's text style word). Here
 * the final trap_R_SetColor(NULL) stays a call.
 */
void CG_DrawTankPositionStatus(const rectDef_t *rect, int32_t stateFilter, int32_t hShader, const float *color,
                               int32_t position)
{
    centity_t *cent;
    float angle;
    float x;

    if (!(cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE)) {
        return;
    }
    if (cg.predictedPlayerState.entityStateFlags & EF_VEHICLE_ALLOW_WEAPON) {
        return;
    }
    cent = &cg_entities[cg.predictedPlayerState.viewLockedEntityNum];
    if (cent->currentState.eType != ET_VEHICLE) {
        return;
    }
    if (stateFilter && cent->currentState.stateFilter != stateFilter) {
        return;
    }
    if (!(cent->currentState.hudTagMask & (1 << position))) {
        return;
    }
    CG_CalcEntityLerpPositions(cent);
    angle = AngleSubtract(cg.refdefViewAngles[1], cent->lerpAngles[1]);
    x = (cg_hudCompassSize.value - 1.0f) * 112.0f + rect->x;
    trap_R_SetColor(color);
    CG_DrawRotatedPic(x, rect->y, rect->w, rect->h, angle, hShader);
    trap_R_SetColor(NULL);
}
