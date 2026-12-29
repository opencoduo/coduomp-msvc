#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawJeepBody (0x30031cb0) — owner draw CG_OD_SLIDE_TAG (same-module Mac
 * symbol). While the local player rides a vehicle without weapon access and
 * the view-locked entity is a vehicle in state 1, draws the shader unrotated
 * with the compass slide applied to its x. The final trap_R_SetColor(NULL) is
 * a tail jump.
 */

/* Vehicle entity state shown by the jeep body element. */
#define CG_JEEP_BODY_STATE_FILTER 1

void CG_DrawJeepBody(const rectDef_t *rect, int32_t hShader, const float *color)
{
    centity_t *cent;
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
    if (cent->currentState.stateFilter != CG_JEEP_BODY_STATE_FILTER) {
        return;
    }
    CG_CalcEntityLerpPositions(cent);
    x = (cg_hudCompassSize.value - 1.0f) * 112.0f + rect->x;
    trap_R_SetColor(color);
    CG_DrawRotatedPic(x, rect->y, rect->w, rect->h, 0, hShader);
    trap_R_SetColor(NULL);
}
