#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <string.h>

/*
 * CG_CheckAmmo (0x30034a00) — RTCW cg_playerstate.c shape (same-module Mac
 * symbol): sums 1000 per round of ammo over the weapons owned in the first
 * weaponBits word and clears the low-ammo state once that reaches 5000;
 * otherwise plays "player_out_of_ammo" on entering the low state and records 2
 * (no ammo) or 1 (low). Holding no weapons in the first 64 bits does nothing.
 */

#define CG_AMMO_WEIGHT 1000
#define CG_AMMO_ENOUGH 5000

void CG_CheckAmmo(void)
{
    int i;
    int total;
    int weapons[WEAPON_BITSET_WORD_COUNT];

    memcpy(weapons, cg.snap->ps.weaponBits, sizeof(weapons));
    if (!weapons[0] && !weapons[1]) {
        return;
    }

    total = 0;
    for (i = 1; i < BG_GetNumWeapons(); i++) {
        if (!(weapons[0] & (1 << i))) {
            continue;
        }
        total += cg.snap->ps.ammo[BG_AmmoForWeapon(i)] * CG_AMMO_WEIGHT;
        if (total >= CG_AMMO_ENOUGH) {
            cg.lowAmmoWarning = 0;
            return;
        }
    }

    if (!cg.lowAmmoWarning) {
        CG_PlayClientSoundAliasByName(cgs.media.soundOutOfAmmo);
    }

    if (total == 0) {
        cg.lowAmmoWarning = 2;
    } else {
        cg.lowAmmoWarning = 1;
    }
}
