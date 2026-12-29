// Source: uo_cgame_mp_x86.dll 0x30030c60..0x30030f10

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawPlayerAmmoValue (0x30030c60) — HUD ammo-count element for the current
 * weapon. Draws the magazine (clip) count and the remaining reserve count inside
 * a rect: for a normal magazine weapon the clip count is drawn left-aligned and
 * the reserve count right-aligned within the rect; for a clip-only weapon (or a
 * weapon whose clip count is unavailable) only the single available count is
 * drawn horizontally centered. Both numbers are clamped to the [0,999] display
 * range and produced through the ring-buffer formatter va().
 * This
 * routine performs no player-movement/think logic; it reads HUD/predicted-player
 * gates, computes ammo counts, and issues the 2D draw traps trap_R_Text_Paint/trap_R_Text_Width.
 * Retail UO routes CG_PLAYER_AMMO_VALUE, CG_PLAYER_AMMOCLIP_VALUE, and
 * CG_PLAYER_AMMO_VALUE_VEHICLE to this handler. The macOS owner-draw jump table
 * routes those same three ids to CG_DrawPlayerAmmoValue, establishing the exact
 * original function name.
 *
 * Non-default register ABI (proven from both callers at 0x3003218a / 0x300321b5):
 *   ECX = vehicle           (0 or 1; selects which entityStateFlags gate applies)
 *   ESI = &rect             (rectDef_t*, only x/y/w consumed)
 *   EBX = drawFontOrScale   (pass-through draw parameter)
 * plus three cdecl stack args (caller cleans 0xc = three dwords):
 *   arg0 (EDX slot) = drawStyleA   (pass-through draw parameter)
 *   arg1 (ECX slot) = drawStyleB   (pass-through draw parameter)
 *   arg2 (EAX slot) = drawColor    (pass-through draw parameter)
 * The four EBX/style/color values are forwarded verbatim into the draw traps;
 * their exact draw-parameter meaning (font handle, scale, style flags, color) is
 * not individually proven here, so they carry role-shaped pass-through names.
 * EBP save/restore, EDI save/restore, and the RET are i386 conventions.
 *
 * Prologue: EBP is zeroed (XOR EBP,EBP) and used as the default reserve/ammo
 * string pointer (NULL) so an un-drawn count is simply a null string.
 */

/* Value clamp used for both counts: the display never shows more than 999. */
enum { CG_AMMO_COUNT_DISPLAY_MAX = 999 }; /* 0x3e7 */

void CG_DrawPlayerAmmoValue(const rectDef_t *rect, int vehicle, int32_t font, float scale, const vec4_t color, int32_t textStyle)
{
    int ammoShown;
    const char *clipStr = NULL;
    int clipShown;
    int32_t ammo;
    const char *ammoStr = NULL;
    const centity_t *cent;
    int32_t weapon;
    int32_t clip;
    float x;

    if (cg.predictedPlayerState.entityStateFlags & EF_ZOOM_FOV_MASK) {
        return;
    }
    if (!vehicle) {
        if (cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE) {
            return;
        }
    } else if (!(cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE)) {
        return;
    }
    if ((cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE) &&
        (cg.predictedPlayerState.vehicleType != 1 || cg.predictedPlayerState.vehiclePosition != 3)) {
        return;
    }
    if (!cg.predictedPlayerState.currentWeapon) {
        return;
    }

    cent = &cg_entities[cg.snap->ps.psClientNum];
    if ((cg.snap->ps.playerStateFlags & PSF_ACTIVE_PLAYER) && cg_weaponSelect.integer >= 0 &&
        cg_weaponSelect.integer < BG_GetNumWeapons()) {
        weapon = cg_weaponSelect.integer;
    } else {
        weapon = cent->currentState.weapon;
    }
    if (!weapon) {
        return;
    }

    /* Mac: the BG_GetInfoForWeapon result is not used; the clip tests call
     * BG_WeaponIsClipOnly and BG_ClipForWeapon. */
    BG_GetInfoForWeapon(weapon);
    ammoShown = 1;
    clipShown = 1;
    ammo = BG_GetTotalAmmoReserve(&cg.predictedPlayerState, weapon);
    if (BG_WeaponIsClipOnly(weapon)) {
        clip = -1;
    } else {
        clip = cg.predictedPlayerState.clips[BG_ClipForWeapon(weapon)];
    }
    if (clip < 0) {
        clipShown = 0;
    }
    if (clip > CG_AMMO_COUNT_DISPLAY_MAX) {
        clip = CG_AMMO_COUNT_DISPLAY_MAX;
    }
    if (ammo < 0) {
        ammoShown = 0;
    }
    if (ammo > CG_AMMO_COUNT_DISPLAY_MAX) {
        ammo = CG_AMMO_COUNT_DISPLAY_MAX;
    }

    if (clipShown) {
        clipStr = va(cg_soundChannelIndexFormat, clip);
    }
    if (ammoShown) {
        ammoStr = va("%i", ammo);
    }

    if (clipShown) {
        if (ammoShown) {
            /* Retail calls each width trap before pushing the paint arguments
             * and pushes the stored x (0x30030df2, 0x30030e14). */
            trap_R_Text_Paint(rect->x, rect->y, font, scale, color, clipStr, 0, 0, textStyle);
            x = rect->x + rect->w - trap_R_Text_Width(ammoStr, font, scale, 0);
            trap_R_Text_Paint(x, rect->y, font, scale, color, ammoStr, 0, 0, textStyle);
            x = rect->x + (rect->w - trap_R_Text_Width("|", font, scale, 0)) * 0.5f;
            trap_R_Text_Paint(x, rect->y, font, scale, color, "|", 0, 0, textStyle);
        } else {
            x = rect->x + (rect->w - trap_R_Text_Width(clipStr, font, scale, 0)) * 0.5f;
            trap_R_Text_Paint(x, rect->y, font, scale, color, clipStr, 0, 0, textStyle);
        }
    } else if (ammoShown) {
        x = rect->x + (rect->w - trap_R_Text_Width(ammoStr, font, scale, 0)) * 0.5f;
        trap_R_Text_Paint(x, rect->y, font, scale, color, ammoStr, 0, 0, textStyle);
    }
}
