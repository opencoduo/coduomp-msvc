// Source: uo_cgame_mp_x86.dll 0x3000fee0..0x300101c7
//
// BG_ParseWeaponInfoFiles — initialize the weapon-info sentinel, then load and parse
// each named weapon definition from the caller's argv array.
// The function allocates weaponInfo_t records, opens "weapons/mp/<name>",
// validates the WEAPONFILE header, parses 293 weapon fields, and rolls back a
// failed record. The Mac cgame symbol BG_ParseWeaponInfoFiles shares the two error
// reporting callees and adds the corresponding initialization call, resolving the
// source name. Original ABI is ordinary cdecl (argv, argc).

#include "../client_recovered.h"
#include "../globals.h"

#include <stdio.h>
#include <string.h>

enum {
    WEAPON_TEXT_SIZE = 8192
};

void BG_ParseWeaponInfoFiles(const char **argv, int argc)
{
    const char *header;
    int headerLen;
    weaponInfo_t *weapon;
    int i;
    int f;
    int len;
    char filename[MAX_QPATH];
    char text[WEAPON_TEXT_SIZE];

    header = "WEAPONFILE";
    headerLen = strlen(header);

    bg_weaponEmptyString = (const char *)trap_Hunk_AllocLowAlignInternal(1, 1);
    *(char *)bg_weaponEmptyString = 0;

    weapon = InitWeaponInfo(0, bg_weaponFieldDefs, BG_WEAPON_FIELD_COUNT);
    SetConfigString("none", (char **)&weapon->pickupName);
    bg_numWeapons = 0;

    for (i = 0; i < argc; i++) {
        bg_numWeapons++;
        weapon = InitWeaponInfo(bg_numWeapons, bg_weaponFieldDefs, BG_WEAPON_FIELD_COUNT);

        sprintf(filename, "%s/", bg_weaponDefsPath);
        strcat(filename, argv[i]);

        if (bg_debugWeaponMessages.integer && bg_debugWeaponMessages.integer != 3)
            Com_DPrintf("Parsing weapon file \"%s\"...\n", filename);

        len = trap_FS_FOpenFile(filename, &f, FS_READ);
        if (len <= 0)
            Com_Error(ERR_DROP, "\x15" "Could not load weapon file '%s'", filename);

        trap_FS_Read(text, headerLen, f);
        text[headerLen] = 0;
        if (strncmp(text, header, headerLen))
            Com_Error(ERR_DROP, "\x15\"%s\" does not appear to be a weapon file", filename);

        len -= headerLen;
        if (len >= WEAPON_TEXT_SIZE)
            Com_Error(ERR_DROP, "\x15\"%s\" Is too long of a weapon file to parse", filename);

        memset(text, 0, sizeof(text));
        trap_FS_Read(text, len, f);
        text[len] = 0;
        trap_FS_FCloseFile(f);

        if (!Info_Validate(text))
            Com_Error(ERR_DROP, "\x15\"%s\" is not a valid weapon file", filename);

        SetConfigString(argv[i], (char **)&weapon->pickupName);

        if (!ParseConfigStringToStruct(weapon, bg_weaponFieldDefs, BG_WEAPON_FIELD_COUNT, text,
                                       WEAPON_FIELD_CUSTOM_TYPE_LIMIT, BG_ParseWeaponInfoSpecificFieldType,
                                       SetConfigString2)) {
            bg_weaponInfos[bg_numWeapons] = NULL;
            bg_numWeapons--;
        }
    }
}
