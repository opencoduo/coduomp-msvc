// Source: uo_cgame_mp_x86.dll 0x30045c10..0x30045c91
//
// CG_WeaponFlash - resolve a named tag on one of a weapon's cached DObj
// handles and play a registered effect on that tag.
// It is a cgame weapon/effect routine,
// not a script builtin.
//
// Custom register+stack ABI (all facts from the single caller at 0x30047efb and
// the callee-clean `add esp,0xc` after the call):
//   EAX (in) = selectViewDObj flag: when nonzero, prefer weapon->viewDObj (+0xc8)
//   EBX (in) = weaponIndex, scaled by sizeof(cgWeaponInfo_t)==0x1c4
//   EDI (in) = model/DObj object id resolved against for the tag (3rd arg of 0xe3)
//   stack arg0 [E+4] = effectHandle passed to CG_PLAY_EFFECT_ON_TAG
//   stack arg1 [E+8] = tagName string (2nd arg of 0xe3), also handed to the draw helper
//   stack arg2 [E+0xc] = gate: nonzero -> also run the weapon-tag draw helper
// The function pushes EBP=arg1 early (mov ebp,[esp+0x14]) and cleans nothing of
// its own args (cdecl callee-observed: `add esp,8`, `ret` with no imm).
//
// DObj selection (0x30045c13..0x30045c3f): dobj = (selectViewDObj &&
// weapon->viewDObj) ? weapon->viewDObj : weapon->worldDObj; if dobj is NULL the
// function returns without touching the engine.

#include "client/cgame/client_recovered.h"
#include "qcommon/fx_types.h"
#include "client/cgame/globals.h"

/*
 * FUN_30045550 - cgame weapon-tag draw/placement helper. Provisional,
 * caller-observed ABI only (this is its sole caller): push order EBP(tagName),
 * EBX(weaponIndex), EDI(model) => C args (model, weaponIndex, tagName); callee
 * cleans nothing (caller does `add esp,0xc`). Named by role: it renders using the just-resolved tag.
 */
void CG_WeaponFlash(int model, int weaponIndex, const vec3_t effectOrigin, qboolean selectViewDObj,
                          const char *tagName, int drawTagModel)
{
    qhandle_t effect;
    qboolean useViewEffect;
    sfx_bolt_info_t boltInfo;

    /* Mac CG_WeaponFlash: a booleanized view test, then one select. */
    useViewEffect = selectViewDObj && cg_weapons[weaponIndex].viewFlashEffect;
    if (useViewEffect) {
        effect = cg_weapons[weaponIndex].viewFlashEffect;
    } else {
        effect = cg_weapons[weaponIndex].worldFlashEffect;
    }
    if (!effect) {
        return;
    }

    boltInfo.entityNum = model;
    boltInfo.boneIndex = trap_FX_GetBoneIndex(model, tagName);
    if (boltInfo.boneIndex < 0) {
        return;
    }
    trap_FX_PlayEntityEffectID(effect, effectOrigin, NULL, &boltInfo);

    if (drawTagModel) {
        CG_FakeTrajectoryEffects(model, weaponIndex, tagName);
    }
}
