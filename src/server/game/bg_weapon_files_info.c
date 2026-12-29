/* BG_SetupWeaponHintStrings, compare_weaponfile_names, BG_SetupWeaponInfo: retail-order piece of bg_weapon_files.c, included by
 * units/bg_weapons.c after bg_weapon_setup.c. */

void BG_SetupWeaponHintStrings(void)
{
    {
        int weapon = 1;
        for (; weapon <= bg_numWeapons; weapon++) {
            weaponInfo_t *weaponInfo = bg_weaponInfos[weapon];

            if (weaponInfo->hintString[0] != '\0' &&
                G_GetHintStringIndex(&weaponInfo->hintStringIndex,
                                     weaponInfo->hintString) == 0) {
                Com_Error(ERR_DROP,
                          COM_ERROR_MARKER
                          "Too many different hintstring values on weapons. "
                          "Max allowed is %i different strings",
                          HINTSTRING_WEAPON_MAX);
            }
        }
    }
}

int compare_weaponfile_names(const void *a, const void *b)
{
    const char *left = *(const char *const *)a;
    const char *right = *(const char *const *)b;

    return Q_stricmp(left, right);
}

void BG_SetupWeaponInfo(void)
{
    char weaponFileConfigstring[WEAPON_FILE_MAX_STRING_CHARS];
    char weaponFileList[WEAPON_FILE_LIST_BUFFER_SIZE];
    const char *weaponFiles[MAX_WEAPON_FILES];
    int alreadyLoaded;

    Com_DPrintf("----------------------\n");
    Com_DPrintf("Game: BG_SetupWeaponInfo\n");

    bg_weaponInfos =
        trap_GetWeaponInfoMemory(
            MAX_WEAPONS * (int)sizeof(*bg_weaponInfos),
            &alreadyLoaded);
    if (bg_weaponInfos == NULL) {
        Com_Error(ERR_DROP,
                  COM_ERROR_MARKER "Could not allocate WeaponInfo array\n");
    }

    memset(bg_ammoTypeNames, 0, sizeof(bg_ammoTypeNames));
    bg_ammoTypeMax[0] = 0;
    /* BG_SetupWeaponInfo: the i386 module seeds
     * ammo/clip type slot 0 with the rodata string "none"; the empty string is
     * only the weapon-file list extension and becomes slot 1 when parsed. */
    bg_ammoTypeNames[0] = WEAPON_AMMO_NONE_NAME;
    bg_numAmmoTypes = 1;

    memset(bg_ammoClipNames, 0, sizeof(bg_ammoClipNames));
    bg_ammoClipSizes[0] = 0;
    bg_ammoClipNames[0] = WEAPON_AMMO_NONE_NAME;
    bg_numAmmoClips = 1;

    memset(weaponFiles, 0, sizeof(weaponFiles));

    if (alreadyLoaded == 0) {
        int weaponFileCount =
            trap_FS_GetFileList(bg_szWeaponsFolder,
                                WEAPON_FILE_LIST_EXTENSION,
                                weaponFileList, sizeof(weaponFileList));
        char *weaponFileName = weaponFileList;

        if (weaponFileCount < 1) {
            Com_Error(ERR_DROP,
                      COM_ERROR_MARKER "No weapon files found in %s.\n",
                      bg_szWeaponsFolder);
        }
        if (weaponFileCount > MAX_WEAPON_FILES) {
            Com_Error(ERR_DROP,
                      COM_ERROR_MARKER
                      "Max number of weapons allowed is %i, found %i.\n",
                      MAX_WEAPON_FILES, weaponFileCount);
        }

        {
            int weaponFile = 0;
            for (;
                 weaponFile < weaponFileCount && weaponFile < MAX_WEAPON_FILES;
                 weaponFile++) {
                size_t weaponFileNameLength = strlen(weaponFileName);

                if (bg_debugWeaponMessages.integer != 0 &&
                    bg_debugWeaponMessages.integer != 2) {
                    Com_DPrintf("Getting weapon file \"%s/%s\" for parsing\n",
                                bg_szWeaponsFolder, weaponFileName);
                }

                weaponFiles[weaponFile] = weaponFileName;
                weaponFileName = &weaponFileName[weaponFileNameLength + 1];
            }
        }

        qsort(weaponFiles, (size_t)weaponFileCount,
                    sizeof(weaponFiles[0]), compare_weaponfile_names);

        weaponFileConfigstring[0] = '\0';
        {
            int weaponFile = 0;
            for (; weaponFile < weaponFileCount; weaponFile++) {
                if (weaponFile > 0) {
                    strcat(weaponFileConfigstring, " ");
                }
                strcat(weaponFileConfigstring, weaponFiles[weaponFile]);
            }
        }

        trap_SetConfigstring(WEAPON_CONFIGSTRING_FILES,
                             weaponFileConfigstring);
        BG_LoadWeaponFiles(weaponFiles, weaponFileCount);
    } else {
        bg_numWeapons = 0;
        {
            int weapon = 1;
            for (;
                 weapon <= MAX_WEAPON_FILES && bg_weaponInfos[weapon] != NULL;
                 weapon++) {
                bg_numWeapons++;
            }
        }
    }

    BG_SetupTransitionTimes();
    BG_SetupAmmoIndexes();
    BG_SetupSharedAmmoIndexes();
    BG_SetupClipIndexes();
    BG_FillInWeaponItems();
    BG_SetupWeaponAlts();
    BG_SetupWeaponHintStrings();

    Com_DPrintf("----------------------\n");
}
