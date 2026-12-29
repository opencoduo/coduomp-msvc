// Source: uo_cgame_mp_x86.dll 0x30044890..0x30044a07
//
// CG_ChangeViewmodelDobj -- rebuild the first-person view-weapon DObj model
// set for one already-registered weapon whose config-string name has changed, and
// re-cache that name.
// There is no matrix/atan2/asin math anywhere in the body: it formats
// "xmodel/<name>" strings, registers XModels, wraps them into engine DObj model
// objects (CG_DOBJ_WRAP_MODEL, trap 0x32), rebuilds the two-element tagged model
// set (CG_CLIENT_DOBJ_CREATE, trap 0xa7), re-acquires the weapon's DObj handle
// (CG_DOBJ_GET_HANDLE, trap 0xa5), and copies the new config name into the
// cgWeaponInfo record. This is weapon-DObj refresh, distinct from the corpus
// AxisToAngles at 0x3004c2a0 (which is a real 3x3-axis->euler routine referenced
// by the dObj cluster / CG_PlayerVehiclePositionAndBlend).
//
// ABI (proven from the sole caller CG_UpdateHandViewmodels,
// 0x30044a10): register-argument client ABI.
//   ECX          = weaponIndex  -- 1..bg_numWeapons; used to index bg_weaponInfos[]
//                                  and cg_weapons[] (stride 0x1c4).
//   arg0 (stack) = configName   -- the incoming weapon config-string name; the
//                                  caller pushes it (PUSH EBX) and cleans one dword
//                                  (ADD ESP,4) => cdecl one-stack-arg.
// The function is caller-cleaned. The 0xa8-byte frame carries the /GS cookie
// (0x30044896 load, 0x300449fb check): the unit is compiled with /GS.
// Both model paths are built with sprintf(buf, "%s%s", "xmodel/", name) and the
// name cache is Q_strncpyz(info->name, configName, 64) inlined by LTCG
// (strncpy of 63 bytes, then name[63] = 0).

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <stdio.h>

/* The model set handed to CG_CLIENT_DOBJ_CREATE: element 0 is the hands model
 * (no attach tag), element 1 the gun model attached at "tag_weapon". */
enum { CG_WEAPON_DOBJ_MODEL_SET_COUNT = 2 };

/* Model registration category passed to trap_R_RegisterModel. */
enum { CG_WEAPON_VIEW_MODEL_CATEGORY = 6 };

void CG_ChangeViewmodelDobj(int weaponIndex, const char *configName)
{
    weaponInfo_t *weapon;
    cgWeaponInfo_t *info;
    XAnimTree *runtimeTree;
    int32_t handle;
    DObjModel modelSet[CG_WEAPON_DOBJ_MODEL_SET_COUNT];
    char handModelPath[MAX_QPATH];
    char gunModelPath[MAX_QPATH];

    if (!weaponIndex) {
        return;
    }

    weapon = BG_GetInfoForWeapon(weaponIndex);
    info = &cg_weapons[weaponIndex];
    if (!info->viewDObjSelf || !weapon->gunModel[0]) {
        return;
    }

    runtimeTree = trap_DObjGetTree(info->viewDObjSelf);
    handle = CG_WeaponDObjHandle(weaponIndex);
    trap_SafeDObjFree(handle, 0);

    sprintf(handModelPath, "%s%s", "xmodel/", weapon->handModel);
    if (configName[0]) {
        modelSet[0].modelIndex = (int16_t)trap_R_RegisterModel(configName, CG_WEAPON_VIEW_MODEL_CATEGORY);
    } else {
        modelSet[0].modelIndex = (int16_t)trap_R_RegisterModel(handModelPath, CG_WEAPON_VIEW_MODEL_CATEGORY);
    }
    modelSet[0].model = trap_R_GetXModelByHandle((int16_t)trap_R_RegisterModel(handModelPath, CG_WEAPON_VIEW_MODEL_CATEGORY));
    modelSet[0].tagName = NULL;
    modelSet[0].ignoreCollision = 0;

    sprintf(gunModelPath, "%s%s", "xmodel/", weapon->gunModel);
    modelSet[1].modelIndex = (int16_t)trap_R_RegisterModel(gunModelPath, CG_WEAPON_VIEW_MODEL_CATEGORY);
    modelSet[1].model = trap_R_GetXModelByHandle(modelSet[1].modelIndex);
    modelSet[1].tagName = "tag_weapon";
    modelSet[1].ignoreCollision = 0;

    trap_DObjCreate(modelSet, CG_WEAPON_DOBJ_MODEL_SET_COUNT, runtimeTree, handle);
    info->viewDObjSelf = (struct DObj_s *)trap_GetDObj(handle);

    Q_strncpyz(info->name, configName, sizeof(info->name));
}
