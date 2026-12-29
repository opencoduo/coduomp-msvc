// Source: uo_cgame_mp_x86.dll 0x300435d0..0x3004488d
//
// CG_RegisterWeapon -- lazily register every client-side model, animation,
// material, effect, sound, icon, and localized string used by one weapon.
//
// /GS unit (cookie at [ESP+0xcc] after the first push). The three reticle and
// overlay materials go through trap_R_RegisterShaderNoMip (0x3003dda0), which
// LTCG inlines together with its CG_DrawInformation(qfalse) loading pump.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <stdio.h>
#include <string.h>

/* Q3 trap float boundary: the float is stored to a local temp and read back as
 * its dword. */
#define CG_WEAPON_DOBJ_MODEL_COUNT 2

void CG_RegisterWeapon(int weaponIndex)
{
    weaponInfo_t *weapon;
    cgWeaponInfo_t *weaponInfo;
    const gitem_t *item;
    itemInfo_t *itemInfo;
    XAnim *anims;
    XAnimTree *tree;
    const char **animName;
    DObjModel models[CG_WEAPON_DOBJ_MODEL_COUNT];
    char modelName[MAX_QPATH];
    float rate;
    int i;
    scr_anim_t anim;

    if (!weaponIndex) {
        return;
    }

    weapon = (weaponInfo_t *)BG_GetInfoForWeapon(weaponIndex);
    weaponInfo = &cg_weapons[weaponIndex];
    if (weaponInfo->registered) {
        return;
    }

    memset(weaponInfo, 0, sizeof(*weaponInfo));
    weaponInfo->registered = qtrue;
    /* The item pointer is read back from weaponInfo->item: MSVC then treats it
     * as possibly aliasing weaponInfo, keeping retail's `lea` and the
     * itemHudIconShader store before the next item->hudIcon load. */
    weaponInfo->item = &bg_itemlist[weaponIndex];
    item = weaponInfo->item;
    itemInfo = &cg_items[weaponIndex];
    CG_RegisterItemVisuals(weaponIndex);
    weaponInfo->lastRunAnim = -1;
    anim.treeIndex = 0;

    if (weapon->gunModel[0]) {
        if (!weapon->handModel || !weapon->handModel[0]) {
            Com_Error(ERR_DROP, "\x15" "CG_RegisterWeapon: No hand model specified for [%s]", weapon->displayName);
        }
        if (!weapon->idleAnim || !weapon->idleAnim[0]) {
            Com_Error(ERR_DROP, "\x15" "CG_RegisterWeapon: No idle anim specified for [%s]", weapon->displayName);
        }

        anims = (XAnim *)trap_XAnimCreateAnims("VIEWMODEL", WEAPON_XANIM_COUNT);
        trap_XAnimBlend(anims, WEAPON_XANIM_ROOT, bg_rootAnimationName, 1, WEAPON_XANIM_COUNT - 1, 0);

        /* The view-model anim names are consecutive weaponInfo_t pointers from
         * idleAnim (+0x1c) to adsDownAnim (+0x74); retail walks them with one
         * pointer (0x300436da) and falls back to idleAnim for empty names. */
        for (i = WEAPON_XANIM_IDLE, animName = &weapon->idleAnim; i < WEAPON_XANIM_COUNT; i++, animName++) {
            if ((*animName)[0]) {
                trap_XAnimPrecache(*animName);
                trap_XAnimCreate(anims, (unsigned short)i, *animName);
            } else {
                trap_XAnimPrecache(weapon->idleAnim);
                trap_XAnimCreate(anims, (unsigned short)i, weapon->idleAnim);
            }
        }

        tree = (XAnimTree *)trap_XAnimCreateTree(anims);
        for (i = 0; i < WEAPON_XANIM_COUNT; i++) {
            weaponInfo->animRates[i] = 1.0f;
        }

        /* Rate = anim length (ms, FILD) / timer (FIDIV), or 0 without a timer.
         * The reload-end anim uses the full reload timer. */
        rate = 0.0f;
        if (weapon->specialFireDelay > 0) {
            rate = (float)trap_XAnimGetLength(anims, WEAPON_XANIM_HOLD_FIRE) / weapon->specialFireDelay;
        }
        weaponInfo->animRates[WEAPON_XANIM_HOLD_FIRE] = rate;
        rate = 0.0f;
        if (weapon->meleeTime > 0) {
            rate = (float)trap_XAnimGetLength(anims, WEAPON_XANIM_MELEE) / weapon->meleeTime;
        }
        weaponInfo->animRates[WEAPON_XANIM_MELEE] = rate;
        rate = 0.0f;
        if (weapon->reloadTime > 0) {
            rate = (float)trap_XAnimGetLength(anims, WEAPON_XANIM_RELOAD) / weapon->reloadTime;
        }
        weaponInfo->animRates[WEAPON_XANIM_RELOAD] = rate;
        rate = 0.0f;
        if (weapon->reloadEmptyTime > 0) {
            rate = (float)trap_XAnimGetLength(anims, WEAPON_XANIM_RELOAD_EMPTY) / weapon->reloadEmptyTime;
        }
        weaponInfo->animRates[WEAPON_XANIM_RELOAD_EMPTY] = rate;
        rate = 0.0f;
        if (weapon->reloadStartTime > 0) {
            rate = (float)trap_XAnimGetLength(anims, WEAPON_XANIM_RELOAD_START) / weapon->reloadStartTime;
        }
        weaponInfo->animRates[WEAPON_XANIM_RELOAD_START] = rate;
        rate = 0.0f;
        if (weapon->reloadTime > 0) {
            rate = (float)trap_XAnimGetLength(anims, WEAPON_XANIM_RELOAD_END) / weapon->reloadTime;
        }
        weaponInfo->animRates[WEAPON_XANIM_RELOAD_END] = rate;
        rate = 0.0f;
        if (weapon->switchRaiseTime > 0) {
            rate = (float)trap_XAnimGetLength(anims, WEAPON_XANIM_RAISE) / weapon->switchRaiseTime;
        }
        weaponInfo->animRates[WEAPON_XANIM_RAISE] = rate;
        rate = 0.0f;
        if (weapon->lowerTime > 0) {
            rate = (float)trap_XAnimGetLength(anims, WEAPON_XANIM_DROP) / weapon->lowerTime;
        }
        weaponInfo->animRates[WEAPON_XANIM_DROP] = rate;
        rate = 0.0f;
        if (weapon->altSwitchRaiseTime > 0) {
            rate = (float)trap_XAnimGetLength(anims, WEAPON_XANIM_ALT_RAISE) / weapon->altSwitchRaiseTime;
        }
        weaponInfo->animRates[WEAPON_XANIM_ALT_RAISE] = rate;
        rate = 0.0f;
        if (weapon->altSwitchLowerTime > 0) {
            rate = (float)trap_XAnimGetLength(anims, WEAPON_XANIM_ALT_DROP) / weapon->altSwitchLowerTime;
        }
        weaponInfo->animRates[WEAPON_XANIM_ALT_DROP] = rate;
        rate = 0.0f;
        if (weapon->adsInTime > 0) {
            rate = (float)trap_XAnimGetLength(anims, WEAPON_XANIM_LMG_DEPLOY) / weapon->adsInTime;
        }
        weaponInfo->animRates[WEAPON_XANIM_LMG_DEPLOY] = rate;
        rate = 0.0f;
        if (weapon->adsOutTime > 0) {
            rate = (float)trap_XAnimGetLength(anims, WEAPON_XANIM_LMG_BREAKDOWN) / weapon->adsOutTime;
        }
        weaponInfo->animRates[WEAPON_XANIM_LMG_BREAKDOWN] = rate;

        anim.animIndex = WEAPON_XANIM_ROOT;
        trap_XAnimClearTreeGoalWeights(tree, anim, 0.0f);
        trap_XAnimSetGoalWeight(tree, anim, 1.0f, 0.0f, weaponInfo->animRates[WEAPON_XANIM_ROOT], 1, 0);

        anim.animIndex = WEAPON_XANIM_ADS_UP;
        if (weapon->adsUpAnim[0] && trap_XAnimIsLooping(anims, anim)) {
            Com_Error(ERR_DROP, "\x15" "CG_RegisterWeapon: ADS anim [%s] cannot be looping", weapon->adsUpAnim);
        }
        anim.animIndex = WEAPON_XANIM_ADS_DOWN;
        if (weapon->adsDownAnim[0] && trap_XAnimIsLooping(anims, anim)) {
            Com_Error(ERR_DROP, "\x15" "CG_RegisterWeapon: ADS anim [%s] cannot be looping", weapon->adsDownAnim);
        }

        /* One path buffer serves both models (both sprintf calls address the
         * same frame slot, 0x30043add/0x30043b24). */
        sprintf(modelName, "%s%s", "xmodel/", weapon->handModel);
        models[0].modelIndex = trap_R_RegisterModel(modelName, R_IMAGE_TRACK_VIEWMODEL);
        models[0].model = trap_R_GetXModelByHandle(models[0].modelIndex);
        models[0].tagName = NULL;
        models[0].ignoreCollision = 0;

        sprintf(modelName, "%s%s", "xmodel/", weapon->gunModel);
        models[1].modelIndex = trap_R_RegisterModel(modelName, R_IMAGE_TRACK_VIEWMODEL);
        models[1].model = trap_R_GetXModelByHandle(models[1].modelIndex);
        models[1].tagName = "tag_weapon";
        models[1].ignoreCollision = 0;

        trap_DObjCreate(models, CG_WEAPON_DOBJ_MODEL_COUNT, tree, CG_WeaponDObjHandle(weaponIndex));
        weaponInfo->viewDObjSelf = (DObj *)trap_GetDObj(CG_WeaponDObjHandle(weaponIndex));
        /* Inlined Q_strncpyz: strncpy 63 bytes, then name[63] = 0 (0x30043ba0..0x30043bb6). */
        Q_strncpyz(weaponInfo->name, weapon->handModel, sizeof(weaponInfo->name));
    }

    if (weapon->worldModel[0]) {
        weaponInfo->worldModelHandle = trap_R_RegisterModel(weapon->worldModel, R_IMAGE_TRACK_MODEL);
    }
    if (weapon->worldModel[0] && !weaponInfo->worldModelHandle) {
        Com_Printf("WARNING: Weapon %s could not load world model\n", weapon->worldModel);
    }

    if (weapon->viewModel[0]) {
        weaponInfo->viewModelHandle = trap_R_RegisterModel(weapon->viewModel, R_IMAGE_TRACK_MODEL);
    } else {
        weaponInfo->viewModelHandle = 0;
    }
    if (weapon->pickupModel[0]) {
        weaponInfo->pickupModelHandle = trap_R_RegisterModel(weapon->pickupModel, R_IMAGE_TRACK_MODEL);
    } else {
        weaponInfo->pickupModelHandle = 0;
    }

    weaponInfo->itemHudIconShader = trap_R_RegisterShader(item->hudIcon, R_IMAGE_TRACK_HUD);
    weaponInfo->itemSelectIconShader = trap_R_RegisterShader(va("%s_select", item->hudIcon), R_IMAGE_TRACK_HUD);
    weaponInfo->itemAmmoIconShader = trap_R_RegisterShader(item->ammoIcon, R_IMAGE_TRACK_HUD);

    if (weapon->reticleCenter[0]) {
        weaponInfo->reticleCenterShader = trap_R_RegisterShaderNoMip(weapon->reticleCenter, R_IMAGE_TRACK_HUD);
    }
    if (weapon->reticleSide[0]) {
        weaponInfo->reticleSideShader = trap_R_RegisterShaderNoMip(weapon->reticleSide, R_IMAGE_TRACK_HUD);
    }
    if (weapon->adsOverlayShader[0]) {
        weaponInfo->adsOverlayShader = trap_R_RegisterShaderNoMip(weapon->adsOverlayShader, R_IMAGE_TRACK_HUD);
    }

    if (weapon->viewFlashEffect[0]) {
        weaponInfo->viewFlashEffect = trap_FX_RegisterEffect(weapon->viewFlashEffect);
    }
    if (weapon->worldFlashEffect[0]) {
        weaponInfo->worldFlashEffect = trap_FX_RegisterEffect(weapon->worldFlashEffect);
    }

    weaponInfo->projectileSound = trap_Com_SoundAliasString(weapon->projectileSound);
    weaponInfo->pullbackSound = trap_Com_SoundAliasString(weapon->pullbackSound);
    weaponInfo->fireSound = trap_Com_SoundAliasString(weapon->fireSound);
    weaponInfo->fireEchoSound = trap_Com_SoundAliasString(weapon->fireEchoSound);
    weaponInfo->lastShotSound = trap_Com_SoundAliasString(weapon->lastShotSound);
    weaponInfo->rechamberSound = trap_Com_SoundAliasString(weapon->rechamberSound);
    weaponInfo->reloadSound = trap_Com_SoundAliasString(weapon->reloadSound);
    weaponInfo->reloadEmptySound = trap_Com_SoundAliasString(weapon->reloadEmptySound);
    weaponInfo->reloadStartSound = trap_Com_SoundAliasString(weapon->reloadStartSound);
    weaponInfo->reloadEndSound = trap_Com_SoundAliasString(weapon->reloadEndSound);
    weaponInfo->raiseSound = trap_Com_SoundAliasString(weapon->raiseSound);
    if (!weaponInfo->raiseSound) {
        weaponInfo->raiseSound = trap_Com_SoundAliasString("weap_raise");
    }
    weaponInfo->altSwitchSound = trap_Com_SoundAliasString(weapon->altSwitchSound);
    weaponInfo->putawaySound = trap_Com_SoundAliasString(weapon->putawaySound);
    if (!weaponInfo->putawaySound) {
        weaponInfo->putawaySound = trap_Com_SoundAliasString("weap_putaway");
    }
    weaponInfo->noteTrackSoundA = trap_Com_SoundAliasString(weapon->noteTrackSoundA);
    weaponInfo->noteTrackSoundB = trap_Com_SoundAliasString(weapon->noteTrackSoundB);
    weaponInfo->noteTrackSoundC = trap_Com_SoundAliasString(weapon->noteTrackSoundC);
    weaponInfo->noteTrackSoundD = trap_Com_SoundAliasString(weapon->noteTrackSoundD);
    weaponInfo->loopFireSound = trap_Com_SoundAliasString(weapon->loopFireSound);
    weaponInfo->stopFireSound = trap_Com_SoundAliasString(weapon->stopFireSound);
    weaponInfo->projectileSoundBlend1 = trap_Com_SoundAliasString(weapon->projectileSoundBlend1);
    weaponInfo->projectileSoundBlend2 = trap_Com_SoundAliasString(weapon->projectileSoundBlend2);
    weaponInfo->deploySound = trap_Com_SoundAliasString(weapon->deploySound);
    weaponInfo->breakdownSound = trap_Com_SoundAliasString(weapon->breakdownSound);

    if (!itemInfo->pickupSound) {
        itemInfo->pickupSound = trap_Com_SoundAliasString("weap_pickup");
    }
    itemInfo->pickupSoundAlt = trap_Com_SoundAliasString(weapon->ammoPickupSound);
    if (!itemInfo->pickupSoundAlt) {
        itemInfo->pickupSoundAlt = trap_Com_SoundAliasString("weap_ammo_pickup");
    }

    if (weapon->shellEjectEffect[0]) {
        weaponInfo->shellEjectEffect = trap_FX_RegisterEffect(weapon->shellEjectEffect);
    }
    if (weapon->lastShotEjectEffect[0]) {
        weaponInfo->lastShotEjectEffect = trap_FX_RegisterEffect(weapon->lastShotEjectEffect);
    } else {
        weaponInfo->lastShotEjectEffect = weaponInfo->shellEjectEffect;
    }

    if (weapon->clipModel[0]) {
        weaponInfo->clipModelHandle = trap_R_RegisterModel(weapon->clipModel, R_IMAGE_TRACK_MODEL);
        if (!weaponInfo->clipModelHandle) {
            CG_Error("Weapon %s does not specify a valid projectile model (%s)\n", weapon->pickupName, weapon->worldModel);
        }
    }
    if (weapon->projectileExplosionEffect[0]) {
        weaponInfo->projectileExplosionEffect = trap_FX_RegisterEffect(weapon->projectileExplosionEffect);
    }
    weaponInfo->projectileExplosionSound = trap_Com_SoundAliasString(weapon->projectileExplosionSound);
    if (weapon->projectileTrailEffect[0]) {
        weaponInfo->projectileTrailEffect = trap_FX_RegisterEffect(weapon->projectileTrailEffect);
    }
    weaponInfo->projectileDLight = weapon->projectileDLight;

    if (weapon->hudIcon[0]) {
        weaponInfo->hudIconShader = trap_R_RegisterShader(weapon->hudIcon, R_IMAGE_TRACK_HUD);
        cgs.media.weaponHudIcons[weaponIndex] = weaponInfo->hudIconShader;
    } else {
        cgs.media.weaponHudIcons[weaponIndex] = cgs.media.usableHintShaders[CURSOR_HINT_ACTIVATE];
    }
    if (weapon->killIcon[0]) {
        trap_R_RegisterShader(weapon->killIcon, R_IMAGE_TRACK_HUD);
    }
    if (weapon->modeIcon[0]) {
        weaponInfo->modeIconShader = trap_R_RegisterShader(weapon->modeIcon, R_IMAGE_TRACK_HUD);
    }
    if (weapon->ammoIcon[0]) {
        weaponInfo->ammoIconShader = trap_R_RegisterShader(weapon->ammoIcon, R_IMAGE_TRACK_HUD);
        cgs.media.weaponAmmoIcons[weaponIndex] = weaponInfo->ammoIconShader;
    } else {
        cgs.media.weaponAmmoIcons[weaponIndex] = cgs.media.usableHintShaders[CURSOR_HINT_ACTIVATE];
    }

    weaponInfo->displayName = trap_SE_TranslateReference(weapon->displayName);
    if (!weaponInfo->displayName) {
        if (cg_languagewarnings.integer) {
            if (cg_languagewarningsaserrors.integer) {
                Com_Error(ERR_LOCALIZATION, "Weapon %s: Could not translate display name \"%s\"", weapon->pickupName, weapon->displayName);
            } else {
                Com_Printf("^3WARNING: Weapon %s: Could not translate display name \"%s\"\n", weapon->pickupName, weapon->displayName);
            }
        }
        weaponInfo->displayName = weapon->displayName;
    }

    weaponInfo->modeName = trap_SE_TranslateReference(weapon->modeName);
    if (!weaponInfo->modeName) {
        if (cg_languagewarnings.integer) {
            if (cg_languagewarningsaserrors.integer) {
                Com_Error(ERR_LOCALIZATION, "Weapon %s: Could not translate mode name \"%s\"", weapon->pickupName, weapon->modeName);
            } else {
                Com_Printf("^3WARNING: Weapon %s: Could not translate mode name \"%s\"\n", weapon->pickupName, weapon->modeName);
            }
        }
        weaponInfo->modeName = weapon->modeName;
    }

    weaponInfo->aiOverlayDescription = trap_SE_TranslateReference(weapon->aiOverlayDescription);
    if (!weaponInfo->aiOverlayDescription) {
        if (cg_languagewarnings.integer) {
            if (cg_languagewarningsaserrors.integer) {
                Com_Error(ERR_LOCALIZATION, "Weapon %s: Could not translate AI overlay description \"%s\"", weapon->pickupName, weapon->aiOverlayDescription);
            } else {
                Com_Printf("^3WARNING: Weapon %s: Could not translate AI overlay description \"%s\"\n", weapon->pickupName, weapon->aiOverlayDescription);
            }
        }
        weaponInfo->aiOverlayDescription = weapon->aiOverlayDescription;
    }
}
