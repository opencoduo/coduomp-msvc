#include "bg_weapon.h"

#include "bg_weapon_binding.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * Complete weapon-definition descriptor table.  The Windows cgame table at
 * 0x300843a8 and Windows game table at 0x200853a8 contain the same 293 names,
 * member offsets, and parse discriminants.  Linux game uses the same table,
 * and the Mac cgame/game code banks retain the common parser names.
 */
#define BG_WEAPON_FIELD(index_, key_, member_, i386_offset_, type_)      { (key_), (int32_t)offsetof(weaponInfo_t, member_), (type_) }
parseField_t bg_weaponFieldDefs[BG_WEAPON_FIELD_COUNT] = {
#include "bg_weapon_field_defs.inc"
};
#undef BG_WEAPON_FIELD

/* Linux game .rodata 0x9cd0c exports this count (293); both Windows modules
 * keep it unreferenced in .rdata (game 0x2006f730, cgame 0x30071778). */
const int bg_iNumWeaponInfoFields = sizeof(bg_weaponFieldDefs) / sizeof(bg_weaponFieldDefs[0]);

/*
 * The seven scans, stores, diagnostics, and return paths agree in the
 * authoritative Windows modules (cgame 0x3000fad0, game 0x2000f880) and the
 * Linux game body at RVA 0x00030263.  Mac traceback symbols independently
 * retain BG_ParseWeaponInfoSpecificFieldType in both modules.
 */
qboolean BG_ParseWeaponInfoSpecificFieldType(void *weaponInfoBase,
                                              const char *value,
                                              int32_t fieldType)
{
    weaponInfo_t *weaponInfo = (weaponInfo_t *)weaponInfoBase;
    int32_t parsed;

    switch (fieldType) {
    case WEAPON_FIELD_PARSE_WEAPON_TYPE:
        for (parsed = 0; parsed < WEAPTYPE_COUNT; ++parsed) {
            if (stricmp(value, bg_weaponTypeNames[parsed]) == 0) {
                weaponInfo->weaponType = (weaponType_t)parsed;
                break;
            }
        }
        if (parsed == WEAPTYPE_COUNT) {
            Com_Error(ERR_DROP, "\x15" "Unknown weapon type \"%s\" in \"%s\"\n",
                            value, weaponInfo->pickupName);
        }
        break;

    case WEAPON_FIELD_PARSE_WEAPON_CLASS:
        for (parsed = 0; parsed < WEAPCLASS_COUNT; ++parsed) {
            if (stricmp(value, bg_weaponClassNames[parsed]) == 0) {
                weaponInfo->weaponClass = (weaponClass_t)parsed;
                break;
            }
        }
        if (parsed == WEAPCLASS_COUNT) {
            Com_Error(ERR_DROP, "\x15" "Unknown weapon class \"%s\" in \"%s\"\n",
                            value, weaponInfo->pickupName);
        }
        break;

    case WEAPON_FIELD_PARSE_AMMO_TYPE:
        for (parsed = 0; parsed < WEAPON_AMMO_TYPE_COUNT; ++parsed) {
            if (stricmp(value, bg_weaponAmmoTypeNames[parsed]) == 0) {
                weaponInfo->ammoType = (weaponAmmoType_t)parsed;
                break;
            }
        }
        if (parsed == WEAPON_AMMO_TYPE_COUNT) {
            Com_Error(ERR_DROP, "\x15" "Unknown ammo type \"%s\" in \"%s\"\n",
                            value, weaponInfo->pickupName);
        }
        break;

    case WEAPON_FIELD_PARSE_OVERLAY_RETICLE:
        for (parsed = 0; parsed < WEAPON_OVERLAY_RETICLE_COUNT; ++parsed) {
            if (stricmp(value, bg_weaponOverlayReticleNames[parsed]) == 0) {
                weaponInfo->adsOverlayReticle = parsed;
                break;
            }
        }
        if (parsed == WEAPON_OVERLAY_RETICLE_COUNT) {
            Com_Error(ERR_DROP,
                "\x15" "Unknown weapon overlay reticle \"%s\" in \"%s\"\n",
                value, weaponInfo->pickupName);
        }
        break;

    case WEAPON_FIELD_PARSE_WEAPON_SLOT:
        for (parsed = 0; parsed < WEAPSLOT_COUNT; ++parsed) {
            if (stricmp(value, bg_weaponSlotNames[parsed]) == 0) {
                weaponInfo->slot = (weaponSlot_t)parsed;
                break;
            }
        }
        if (parsed == WEAPSLOT_COUNT) {
            Com_Error(ERR_DROP, "\x15" "Unknown weapon slot \"%s\" in \"%s\"\n",
                            value, weaponInfo->pickupName);
        }
        break;

    case WEAPON_FIELD_PARSE_WEAPON_STANCE:
        for (parsed = 0; parsed < WEAPON_STANCE_COUNT; ++parsed) {
            if (stricmp(value, bg_weaponStanceNames[parsed]) == 0) {
                weaponInfo->stance = parsed;
                break;
            }
        }
        if (parsed == WEAPON_STANCE_COUNT) {
            Com_Error(ERR_DROP, "\x15" "Unknown weapon stance \"%s\" in \"%s\"\n",
                            value, weaponInfo->pickupName);
        }
        break;

    case WEAPON_FIELD_PARSE_PROJECTILE_EXPLOSION:
        for (parsed = 0; parsed < WEAPON_GRENADE_TYPE_COUNT; ++parsed) {
            if (stricmp(value, bg_weaponGrenadeTypeNames[parsed]) == 0) {
                weaponInfo->projectileExplosionType = parsed;
                break;
            }
        }
        if (parsed == WEAPON_GRENADE_TYPE_COUNT) {
            Com_Error(ERR_DROP,
                "\x15" "Unknown projectile explosion \"%s\" in \"%s\"\n",
                value, weaponInfo->pickupName);
        }
        break;

    default:
        Com_Error(ERR_DROP, "\x15" "Bad field type %i in %s\n",
                        fieldType, weaponInfo->pickupName);
        return qfalse;
    }
    return qtrue;
}
