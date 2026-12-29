#include <stdint.h>
#include "server/game/recovered_game.h"
#include "server/game/g_syscalls.h"
#include "bg_weapon.h"

void BG_CopyWeaponString(const char **dest, const char *src);

weaponInfo_t *BG_AllocWeaponInfoDefaults(int weapon,
                                         const parseField_t *fields,
                                         int fieldCount)
{
    weaponInfo_t *weaponInfo =
        (weaponInfo_t *)trap_Hunk_AllocLowInternal((int)sizeof(*weaponInfo));
    const parseField_t *field;
    int fieldIndex;

    bg_weaponInfos[weapon] = weaponInfo;
    weaponInfo->weaponIndex = weapon;
    BG_CopyWeaponString(&weaponInfo->pickupName, "");

    for (fieldIndex = 0, field = fields; fieldIndex < fieldCount; fieldIndex++, field++) {
        if (field->type == PARSE_FIELD_STRING_ALLOC) {
            BG_CopyWeaponString((const char **)(void *)
                                    &((uint8_t *)weaponInfo)
                                        [field->offset],
                                "");
        }
    }

    return weaponInfo;
}
