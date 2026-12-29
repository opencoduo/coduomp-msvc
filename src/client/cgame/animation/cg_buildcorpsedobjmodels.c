// Source: uo_cgame_mp_x86.dll 0x300058f0..0x30005b50
//
// BG_UpdatePlayerDObj -- (re)build the DObj model set of a player or corpse
// entity and commit it to the engine.  Same shape as the game module's
// BG_UpdatePlayerDObj (game 0x5730): weapon suppression on a vehicle seat,
// free-on-invalid, skip-when-unchanged, base model, six attach models, and the
// cg_version bump.  The cgame copy adds the held-weapon world model on the hand tag.
//
// Register ABI (callers CG_Corpse 0x300346c0 and the inlined
// CG_UpdatePlayerDObj in CG_SetNextSnap): EDX = existing DObj (tested only for
// non-NULL), EBX = ci, stack = es, dObjVersion.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

enum {
    CG_PLAYER_DOBJ_MODEL_CAPACITY = 1 + CLIENT_INFO_ATTACHMENT_COUNT + 1
};


void BG_UpdatePlayerDObj(DObj *obj, entityState_t *es, clientInfo_t *ci, uint8_t *dObjVersion)
{
    DObjModel models[CG_PLAYER_DOBJ_MODEL_CAPACITY];
    int modelCount;
    XAnimTree *animTree;
    qboolean dobjExists;
    int weapon;
    int i;
    cgWeaponInfo_t *weapInfo;

    dobjExists = trap_DObjExists(obj);
    weapon = es->weapon;
    if (es->eFlags & EF_RESTRICTED_MASK) {
        if (!BG_AllowPlayerWeaponAtVehiclePos((es->vehicleAnimState & VEHICLE_ANIM_STATE_TYPE_MASK) >> VEHICLE_ANIM_STATE_TYPE_SHIFT,
                                              (es->vehicleAnimState & VEHICLE_ANIM_STATE_POS_MASK) >> VEHICLE_ANIM_STATE_POS_SHIFT))
            weapon = 0;
    }

    if (!ci->infoValid || !ci->modelName[0]) {
        trap_SafeDObjFree(es->number, 1);
        return;
    }

    if (dobjExists) {
        if (ci->dobjSavedModel == weapon && !ci->dobjNeedsUpdate && ci->dobjVersion == *dObjVersion)
            return;
        trap_SafeDObjFree(es->number, 0);
    }

    modelCount = 0;
    animTree = ci->animTree;

    models[modelCount].modelIndex = BG_GetSurfIndex(ci->modelName);
    if (!models[modelCount].modelIndex)
        Com_Error(ERR_DROP, bg_couldNotLoadModelErrorFormat, ci->modelName);
    models[modelCount].model = BG_GetXModel(ci->modelName);
    models[modelCount].tagName = NULL;
    models[modelCount].ignoreCollision = 0;
    modelCount++;

    for (i = 0; i < CLIENT_INFO_ATTACHMENT_COUNT; i++) {
        if (!ci->attachModelNames[i][0])
            continue;

        models[modelCount].modelIndex = BG_GetSurfIndex(ci->attachModelNames[i]);
        if (!models[modelCount].modelIndex)
            Com_Error(ERR_DROP, bg_couldNotLoadModelErrorFormat, ci->attachModelNames[i]);
        models[modelCount].model = BG_GetXModel(ci->attachModelNames[i]);
        models[modelCount].tagName = ci->attachTagNames[i];
        models[modelCount].ignoreCollision = 0;
        modelCount++;
    }

    if (weapon && es->number == ci->clientNum) {
        weapInfo = &cg_weapons[weapon];
        if (weapInfo->worldModelHandle) {
            models[modelCount].model = trap_R_GetXModelByHandle(weapInfo->worldModelHandle);
            models[modelCount].modelIndex = weapInfo->worldModelHandle;
            models[modelCount].tagName = ci->gunHandLeft ? bg_leftWeaponTagName : bg_rightWeaponTagName;
            models[modelCount].ignoreCollision = 0;
            modelCount++;
        }
    }

    BG_DObjCreate(models, modelCount, animTree, es->number);

    ci->dobjSavedModel = weapon;
    if (ci->dobjNeedsUpdate) {
        ci->dobjNeedsUpdate = 0;
        ci->dobjVersion++;
    }
    *dObjVersion = ci->dobjVersion;
}
