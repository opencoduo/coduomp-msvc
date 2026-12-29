/* BG_UpdatePlayerDObj: retail-order piece of animation.c, included by
 * units/bg_animation.c after bg_player_animation.c; animation.c supplies the
 * declarations and the BG_GetSurfIndex/BG_GetXModel/BG_DObjCreate helpers. */

/* 0x1f556 BG_UpdatePlayerDObj
 *
 * Updates the player's DObj (Dynamic Object) model. Builds a DObjModel array
 * from clientInfo and creates/updates the DObj. Handles vehicle weapon state
 * and attached models.
 */
void BG_UpdatePlayerDObj(gentity_t *ent, const gentity_t *entState,
                         clientInfo_t *ci,
                         uint8_t *dObjVersion)
{
    DObjModel models[BG_PLAYER_DOBJ_MODEL_CAPACITY];
    int modelCount;
    XAnimTree *animTree;

    qboolean dobjExists = trap_DObjExists(ent);
    uint32_t modelIndex = entState->s.weapon;
    if ((entState->s.eFlags & EF_RESTRICTED_MASK) != 0) {
        if (BG_AllowPlayerWeaponAtVehiclePos((vehicle_type_t)((entState->s.vehicleAnimState & VEHICLE_ANIM_STATE_TYPE_MASK) >> VEHICLE_ANIM_STATE_TYPE_SHIFT),
                                           (entState->s.vehicleAnimState & VEHICLE_ANIM_STATE_POS_MASK) >> VEHICLE_ANIM_STATE_POS_SHIFT) == 0) {
            modelIndex = 0;
        }
    }

    if (ci->infoValid == 0 || ci->modelName[0] == '\0') {
        trap_SafeDObjFree(entState->s.number, 1);
        return;
    }

    if (dobjExists) {
        if (ci->dobjSavedModel == modelIndex &&
            ci->dobjNeedsUpdate == 0 &&
            ci->dobjVersion == *dObjVersion) {
            return;
        }
        trap_SafeDObjFree(entState->s.number, 0);
    }

    /* Build DObjModel array */

    modelCount = 0;
    animTree = ci->animTree;

    /* Base model */
    /* FUN_0002e6ec is constant-zero in the i386 binary. */
    models[modelCount].modelIndex = BG_GetSurfIndex(ci->modelName);
    models[modelCount].model = BG_GetXModel(ci->modelName);
    models[modelCount].tagName = NULL;
    models[modelCount].ignoreCollision = 0;
    modelCount++;

    /* Attached models */
    {
        int slot = 0;
        for (; slot < CLIENT_INFO_ATTACHMENT_COUNT; slot++) {
            if (ci->attachModelNames[slot][0] == '\0') {
                continue;
            }

            /* FUN_0002e6ec is constant-zero in the i386 binary. */
            models[modelCount].modelIndex = BG_GetSurfIndex(ci->attachModelNames[slot]);
            models[modelCount].model = BG_GetXModel(ci->attachModelNames[slot]);
            models[modelCount].tagName = ci->attachTagNames[slot];
            models[modelCount].ignoreCollision = (ent->attachIgnoreCollision & (1 << slot)) != 0;
            modelCount++;
        }
    }

    BG_DObjCreate(models, (uint16_t)modelCount, animTree,
                        entState->s.number);

    ci->dobjSavedModel = modelIndex;
    if (ci->dobjNeedsUpdate != 0) {
        ci->dobjNeedsUpdate = 0;
        ci->dobjVersion++;
    }
    *dObjVersion = ci->dobjVersion;
}
