/* BG_LoadWeaponFiles: retail-order piece of bg_weapon_files.c, included by
 * units/bg_weapons.c after bg_weapon_alloc.c. */

void BG_LoadWeaponFiles(const char **weaponFiles, int weaponFileCount)
{
    weaponInfo_t *defaultWeaponInfo;

    const char *magic = WEAPON_FILE_MAGIC;
    int magicLength = strlen(magic);
    int handle;
    int fileLength;
    char info[WEAPON_FILE_BUFFER_SIZE];
    char path[MAX_QPATH];

    bg_weaponEmptyString = (const char *)trap_Hunk_AllocLowAlignInternal(1, 1);
    ((char *)bg_weaponEmptyString)[0] = '\0';

    defaultWeaponInfo = BG_AllocWeaponInfoDefaults(0, bg_weaponFieldDefs, BG_WEAPON_FIELD_COUNT);
    BG_CopyWeaponString(&defaultWeaponInfo->pickupName, WEAPON_AMMO_NONE_NAME);

    bg_numWeapons = 0;

    {
        int weaponFile = 0;
        for (; weaponFile < weaponFileCount; weaponFile++) {
            weaponInfo_t *weaponInfo;

            bg_numWeapons++;
            weaponInfo = BG_AllocWeaponInfoDefaults(bg_numWeapons,
                                                    bg_weaponFieldDefs,
                                                    BG_WEAPON_FIELD_COUNT);

            sprintf(path, "%s/", bg_szWeaponsFolder);
            strcat(path, weaponFiles[weaponFile]);

            if (bg_debugWeaponMessages.integer != 0 &&
                bg_debugWeaponMessages.integer != 2) {
                Com_DPrintf("Parsing weapon file \"%s\"...\n", path);
            }

            fileLength = trap_FS_FOpenFile(path, &handle, FS_READ);
            if (fileLength <= 0) {
                Com_Error(ERR_DROP,
                          COM_ERROR_MARKER "Could not load weapon file '%s'",
                          path);
            }

            trap_FS_Read(info, magicLength, handle);
            info[magicLength] = '\0';
            if (strncmp(info, magic, magicLength) != 0) {
                Com_Error(ERR_DROP,
                          COM_ERROR_MARKER
                          "\"%s\" does not appear to be a weapon file",
                          path);
            }

            fileLength -= magicLength;
            if (fileLength >= WEAPON_FILE_BUFFER_SIZE) {
                Com_Error(ERR_DROP,
                          COM_ERROR_MARKER
                          "\"%s\" Is too long of a weapon file to parse",
                          path);
            }

            memset(info, 0, sizeof(info));
            trap_FS_Read(info, fileLength, handle);
            info[fileLength] = '\0';
            trap_FS_FCloseFile(handle);

            if (Info_Validate(info) == 0) {
                Com_Error(ERR_DROP,
                          COM_ERROR_MARKER "\"%s\" is not a valid weapon file",
                          path);
            }

            BG_CopyWeaponString(&weaponInfo->pickupName, weaponFiles[weaponFile]);

            if (ParseConfigStringToStruct(weaponInfo, bg_weaponFieldDefs,
                                          BG_WEAPON_FIELD_COUNT, info,
                                          WEAPON_FIELD_CUSTOM_TYPE_LIMIT,
                                          BG_ParseWeaponInfoSpecificFieldType,
                                          BG_CopyWeaponStringForParser) == 0) {
                bg_weaponInfos[bg_numWeapons] = NULL;
                bg_numWeapons--;
            }
        }
    }
}
