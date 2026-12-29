#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawTankBody (0x30031d50) — owner draw CG_OD_ROTATED_TAG (same-module Mac
 * symbol). While the local player rides a vehicle without weapon access and
 * the view-locked entity is a vehicle (in state `stateFilter` when nonzero),
 * draws the shader rotated by the view yaw relative to the vehicle's yaw, with
 * the compass slide applied to its x. The final trap_R_SetColor(NULL) is a
 * tail jump.
 */
void CG_DrawTankBody(const rectDef_t *rect, int32_t stateFilter, int32_t hShader, const float *color)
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
    CG_CalcEntityLerpPositions(cent);
    angle = AngleSubtract(cg.refdefViewAngles[1], cent->lerpAngles[1]);
    x = (cg_hudCompassSize.value - 1.0f) * 112.0f + rect->x;
    trap_R_SetColor(color);
    CG_DrawRotatedPic(x, rect->y, rect->w, rect->h, angle, hShader);
    trap_R_SetColor(NULL);
}
