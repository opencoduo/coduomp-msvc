// Source: uo_cgame_mp_x86.dll 0x30034880..0x300349f3
//
// CG_ResetPlayerEntity — Q3 cg_players.c shape. The single cdecl argument is the
// centity (currentState first: number +0x0, eFlags +0x8, clientNum +0x94). Unless
// EF_DEAD is set, reset the client's four XAnim nodes through the inlined trap
// wrappers 0x3003e750 (0x8a) and 0x3003e8e0 (0x90), then clear the legs and torso
// animation slots (0x30 bytes each) and seed their yaw/lean angles from the view
// angles. The inlined wrappers' float parameters become the frame's arg-slot and
// two-local stores. The debug trailer prints with retail's "%i" format and the
// float yaw promoted to double, as in Q3.

#include <string.h>
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_ResetPlayerEntity(entityState_t *renderEntity)
{
    clientInfo_t *ci;
    XAnimTree *tree;

    ci = &bgs.clientinfo[renderEntity->clientNumBits];

    if (!(renderEntity->eFlags & EF_DEAD)) {
        tree = ci->animTree;
        trap_XAnimClearTreeGoalWeights(tree, bgs.rootAnimHandle, 0.0f);
        trap_XAnimSetCompleteGoalWeight(tree, bgs.resolvedTorsoAnimHandle.animIndex, 0.0f, 0.0f, 1.0f, 0, 0);
        trap_XAnimSetCompleteGoalWeight(tree, bgs.resolvedLegsAnimHandle.animIndex, 1.0f, 0.0f, 1.0f, 0, 0);
        trap_XAnimSetCompleteGoalWeight(tree, bgs.resolvedTurningAnimHandle.animIndex, 0.0f, 0.0f, 1.0f, 0, 0);

        memset(&ci->legsYawAngle, 0, sizeof(bg_anim_slot_t));
        ci->legsYawAngle = ci->viewYaw;
        ci->legsYawActive = qfalse;
        ci->legsTimer = 0;
        ci->legsAnim = 0;

        memset(&ci->torsoYawAngle, 0, sizeof(bg_anim_slot_t));
        ci->torsoYawAngle = ci->viewYaw;
        ci->torsoYawActive = qfalse;
        ci->leanAngle = ci->viewPitch;
        ci->leanActive = qfalse;
    }

    if (cg_debugPosition.integer) {
        CG_Printf("%i ResetPlayerEntity yaw=%i\n", renderEntity->numberBits, ci->torsoYawAngle);
    }
}
