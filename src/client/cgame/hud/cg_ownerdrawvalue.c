// Source: uo_cgame_mp_x86.dll 0x30031720..0x30031864
//
// CG_GetValue -- numeric-value callback installed in DC slot +0x58.
// It returns HUD values used by Item_OwnerDraw_Paint color ranges.  The switch
// and all integer-to-float conversions below come directly from x87 FILD/FIDIV.

#include "client/cgame/client_recovered.h"

enum cgOwnerDrawValueId {
    CG_PLAYER_HEALTH = 4,
    CG_PLAYER_AMMO_VALUE = 5,
    CG_PLAYER_SCORE = 21, /* Exact retail uo/menudef.h name; reads score at 0x30031824. */
    CG_ODV_HUD_STAT_E0 = 27,
    CG_ODV_HUD_STAT_DC = 28,
    CG_SELECTEDPLAYER_HEALTH = 41,
    CG_PLAYER_CLIP_VALUE = 70
};

/* Q3 TA CG_GetValue with CoD's relative colour-range argument. */
float CG_GetValue(int ownerDraw, int type)
{
    centity_t *cent;
    clientInfo_t *ci;
    playerState_t *ps;
    int32_t ammoIndex;
    int32_t clipIndex;

    cent = &cg_entities[cg.snap->ps.psClientNum];
    ps = &cg.snap->ps;

    switch (ownerDraw) {
    case CG_SELECTEDPLAYER_HEALTH:
        ci = &bgs.clientinfo[cg_hudEmitClientTable[CG_GetSelectedPlayer()]];
        /* 0x3003177f: retail returns the health only for a slot whose
         * infoValid is clear; a valid slot takes the -1 default. */
        if (!ci->infoValid) {
            return ci->health;
        }
        break;
    case CG_PLAYER_AMMO_VALUE:
        if (cent->currentState.weapon) {
            /* 0x3003179a: each arm looks the weapon up itself (Mac: the relative
             * arm holds one BG_AmmoForWeapon result; the plain arm calls it again). */
            if (type == COLOR_RANGE_RELATIVE) {
                ammoIndex = BG_AmmoForWeapon(cent->currentState.weapon);
                return (float)ps->ammo[ammoIndex] / BG_GetAmmoTypeMax(ammoIndex);
            }
            return ps->ammo[BG_AmmoForWeapon(cent->currentState.weapon)];
        }
        break;
    case CG_PLAYER_CLIP_VALUE:
        if (cent->currentState.weapon) {
            if (type == COLOR_RANGE_RELATIVE) {
                clipIndex = BG_ClipForWeapon(cent->currentState.weapon);
                return (float)ps->clips[clipIndex] / BG_GetAmmoClipSize(clipIndex);
            }
            return ps->clips[BG_ClipForWeapon(cent->currentState.weapon)];
        }
        break;
    case CG_PLAYER_SCORE:
        if (bgs.clientinfo[ps->psClientNum].infoValid) {
            return bgs.clientinfo[ps->psClientNum].score;
        }
        return 0;
    case CG_PLAYER_HEALTH:
        if (!bgs.clientinfo[ps->psClientNum].infoValid) {
            return 0;
        }
        return bgs.clientinfo[ps->psClientNum].health;
    /* 0x3003184f/0x30031856: 28 reads cgs.scores1 and 27 cgs.scores2, in the
     * Q3 TA RED_SCORE/BLUE_SCORE block order. */
    case CG_ODV_HUD_STAT_DC:
        return cgs.scores1;
    case CG_ODV_HUD_STAT_E0:
        return cgs.scores2;
    default:
        break;
    }
    return -1;
}



