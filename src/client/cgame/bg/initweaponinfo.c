#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include <stdint.h>

// Source: uo_cgame_mp_x86.dll 0x30010df0..0x30010f65
//
// BG_SetupWeaponInfo — the weapon-info registration entry point. It:
//   1. Allocates (or fetches) the engine-owned bg_weaponInfos pointer array via
//      CG_GET_WEAPON_INFO_MEMORY (trap 0xcb), storing the base at bg_weaponInfos; a NULL return
//      is a fatal "Could not allocate WeaponInfo array" error. The trap also
//      uses 0x200 as the original 32-bit pointer-array allocation size, and
//      writes the previous-owner flag through loadedFlag below.
//   2. Resets the two per-slot dedup tables — the ammo-type table
//      (bg_ammoTypeNames[]/bg_ammoTypeMax[], count bg_numAmmoTypes) and the
//      clip table (bg_ammoClipNames[]/bg_ammoClipSizes[], count bg_numAmmoClips):
//      it zeroes all 128 name entries, zeroes value entry [0], and reserves
//      index 0 as "none" with each count seeded to 1.
//   3. If loadedFlag == 0 (fresh load): copies the CS_WEAPONS config string (the
//      space-separated weapon-name list, config string 7) into a local buffer,
//      tokenizes it on spaces into an argv array, and hands it to
//      BG_ParseWeaponInfoFiles(argv, argc) which populates the weaponInfo_t records.
//      If loadedFlag != 0 (array already populated): it instead recounts the
//      non-NULL entries in bg_weaponInfos[1..127] into bg_numWeapons.
//   4. Runs the derived-table passes: BG_SetupTransitionTimes,
//      BG_SetupAmmoIndexes, BG_SetupSharedAmmoIndexes, BG_SetupClipIndexes,
//      BG_FillInWeaponItems, BG_SetupWeaponAlts.
//
// Named by behavior — the weaponInfo_t array allocation,
// the "Could not allocate WeaponInfo array" fatal string, and the weapon-list
// parse — matching the cgame_mp.dll "BG_SetupWeaponInfo" name-bank entry.
//
// The /GS cookie around the weapon-list buffer comes from the unit's
// stack-protection setting in modules/cgame/units.mk.
//
// The trap dispatcher and Com_Error are the caller-observed ABI records in
// client_recovered.h; the six worker passes are declared there too.

enum {
    BG_WEAPON_LIST_BUFSIZE = 8192
};

void BG_SetupWeaponInfo(void)
{
    char *argv[MAX_WEAPONS];
    char weaponList[BG_WEAPON_LIST_BUFSIZE];
    int loaded;
    int argc;
    int i;
    char *p;

    bg_weaponInfos = (weaponInfo_t **)trap_GetWeaponInfoMemory(sizeof(weaponInfo_t *) * MAX_WEAPONS, &loaded);
    if (!bg_weaponInfos) {
        Com_Error(ERR_DROP, "\x15" "Could not allocate WeaponInfo array\n");
    }

    for (i = 0; i < MAX_AMMO_TYPES; i++) {
        bg_ammoTypeNames[i] = NULL;
    }
    bg_ammoTypeNames[0] = "none";
    bg_ammoTypeMax[0] = 0;
    bg_numAmmoTypes = 1;

    for (i = 0; i < MAX_AMMO_TYPES; i++) {
        bg_ammoClipNames[i] = NULL;
    }
    bg_ammoClipNames[0] = "none";
    bg_ammoClipSizes[0] = 0;
    bg_numAmmoClips = 1;

    for (i = 0; i < MAX_WEAPON_FILES; i++) {
        argv[i] = NULL;
    }

    if (!loaded) {
        // CS_WEAPONS is the space-separated weapon-name list; split it in place.
        strcpy(weaponList, CG_ConfigString(CS_WEAPONS));
        p = weaponList;
        argc = 1;
        argv[0] = p;
        while (*p) {
            if (*p == ' ') {
                *p = 0;
                p++;
                if (!*p) {
                    break;
                }
                if (*p != ' ') {
                    argv[argc] = p;
                    argc++;
                }
            } else {
                p++;
            }
        }
        BG_ParseWeaponInfoFiles((const char **)argv, argc);
    } else {
        // Recount the weapons already registered in the shared array.
        bg_numWeapons = 0;
        do {
            if (!bg_weaponInfos[bg_numWeapons + 1]) {
                break;
            }
            bg_numWeapons++;
        } while (bg_numWeapons <= MAX_WEAPON_FILES - 1);
    }

    BG_SetupTransitionTimes();
    BG_SetupAmmoIndexes();
    BG_SetupSharedAmmoIndexes();
    BG_SetupClipIndexes();
    BG_FillInWeaponItems();
    BG_SetupWeaponAlts();
}
