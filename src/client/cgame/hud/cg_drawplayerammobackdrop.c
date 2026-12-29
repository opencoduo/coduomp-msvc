#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>

// Source: uo_cgame_mp_x86.dll 0x3002eb90..0x3002ec0a
//
// CG_DrawPlayerAmmoBackdrop — owner draws CG_PLAYER_AMMO_BACKDROP (vehicle 0)
// and CG_PLAYER_AMMO_BACKDROP_VEHICLE (vehicle 1): draws the ammo backdrop
// shader in the owner-draw color unless a forced stance is active, the vehicle
// state does not match the requested view, a vehicle seat other than the jeep
// gunner is occupied, or no weapon is held. Retail re-tests EF_IN_VEHICLE after
// the view check, so that test is a separate statement. Under LTCG `vehicle`
// arrives in ECX and the rect in ESI.

#define CG_AMMO_BACKDROP_VEHICLE_POSITION 3

void CG_DrawPlayerAmmoBackdrop(const rectDef_t *rect, int vehicle, const float *color, qhandle_t hShader)
{
    if (cg.predictedPlayerState.entityStateFlags & EF_FORCED_STANCE_MASK) {
        return;
    }
    if (!vehicle) {
        if (cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE) {
            return;
        }
    } else if (!(cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE)) {
        return;
    }
    if ((cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE)
        && !BG_AllowPlayerWeaponAtVehiclePos(cg.predictedPlayerState.vehicleType, cg.predictedPlayerState.vehiclePosition)) {
        return;
    }
    if (!cg.predictedPlayerState.currentWeapon) {
        return;
    }
    trap_R_SetColor(color);
    CG_DrawPic(rect->x, rect->y, rect->w, rect->h, hShader);
    trap_R_SetColor(NULL);
}
