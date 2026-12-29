// Source: uo_cgame_mp_x86.dll weapon console handlers at the RVAs shown.
// Evidence: corresponding records.

#include <stdint.h>
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_NextWeapon_f(void) /* 0x300474c0 */
{
    if (CG_ScoreboardDisplayed()) {
        CG_ScrollScoreboardUp();
        return;
    }
    /* The binary SPLITS CG_WeaponCommandReady's gates around the vehicle branch: only
     * cg.snap!=NULL (0x300474f1) and !PMF_FOLLOW (0x300474fc test ch,0x40) gate the
     * "nextvehslot" command; PSF_ACTIVE_PLAYER (0x30047522) and the
     * weaponCycleDelay time check (0x30047539) come AFTER the vehicle branch and gate
     * ONLY CG_CycleWeap. A prior pass called the bundled CG_WeaponCommandReady() before
     * the vehicle branch, so the vehicle-slot command wrongly required PSF + the cycle
     * delay too. (CG_AltWeapon_f/CG_WeaponSlot_f keep the bundled helper -- their binary
     * gates all four before the vehicle test.) */
    if (cg.snap == NULL) return;
    if ((cg.predictedPlayerState.playerStateFlags & PMF_FOLLOW) != 0) return;
    if (cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE) {
        trap_SendClientCommand("nextvehslot");
        return;
    }
    if ((cg.snap->ps.playerStateFlags & PSF_ACTIVE_PLAYER) == 0) return;
    if ((int32_t)(cg.time - (uint32_t)cg.weaponSelectTime) <
        cg_weaponCycleDelay.integer) return;
    cg.weaponSelectTime = cg.time;
    CG_CycleWeap(1, 0);
}

void CG_PrevWeapon_f(void) /* 0x30047550 */
{
    if (CG_ScoreboardDisplayed()) {
        CG_ScrollScoreboardDown();
        return;
    }
    /* Same split as CG_NextWeapon_f: cg.snap!=NULL (0x30047588) and !PMF_FOLLOW
     * (0x30047597) gate "prevvehslot"; PSF_ACTIVE_PLAYER (0x300475b9) and the
     * weaponCycleDelay time check (0x300475d1) come AFTER the vehicle branch and gate
     * only CG_CycleWeap. A prior pass used the bundled CG_WeaponCommandReady() first. */
    if (cg.snap == NULL) return;
    if ((cg.predictedPlayerState.playerStateFlags & PMF_FOLLOW) != 0) return;
    if (cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE) {
        trap_SendClientCommand("prevvehslot");
        return;
    }
    if ((cg.snap->ps.playerStateFlags & PSF_ACTIVE_PLAYER) == 0) return;
    if ((int32_t)(cg.time - (uint32_t)cg.weaponSelectTime) <
        cg_weaponCycleDelay.integer) return;
    cg.weaponSelectTime = cg.time;
    CG_CycleWeap(0, 0);
}
