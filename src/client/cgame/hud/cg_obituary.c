// Source: uo_cgame_mp_x86.dll 0x30022270..0x30022654 (jump tables 0x30022610..0x30022654)
//
// CG_Obituary — construct the target/attacker names and team colors for a kill
// event, choose the kill icon, maintain the local "fragged by" string, issue the
// local-player kill center print, and submit the obituary to cgame trap 4.
// Diagnostic and icon strings, its EV_OBITUARY dispatcher caller at 0x300234d5,
// and the complete dataflow prove the name.  The size-only Scr_Vehicle_Think
// guess is rejected.

#include "../client_recovered.h"
#include "../globals.h"

#include <stdint.h>
#include <string.h>

enum {
    CG_OBITUARY_MAX_CLIENTS = 64,
    CG_OBITUARY_WORLD_ATTACKER = 1022,
    CG_OBITUARY_MOD_FLAG = 0x80,
    /* 0x3002242c/0x300224bb copy 31 bytes and 0x30022446/0x300224d2
     * terminate at byte 31. Appending "^7" occupies bytes 31..33, proving
     * both the 32-byte name view and the 34-byte colored-name locals. */
    CG_OBITUARY_NAME_SIZE = 32,
    CG_OBITUARY_COLORED_NAME_SIZE = 34,
    CG_OBITUARY_CENTERPRINT_SUPPRESS_FLAG = 0x40000,
    CG_OBITUARY_CENTERPRINT_PRIORITY = 1,

    CG_OBIT_MOD_MELEE = 7,
    CG_OBIT_MOD_HEADSHOT = 8,
    CG_OBIT_MOD_ARTILLERY = 13,
    CG_OBIT_MOD_DROWN = 15,
    CG_OBIT_MOD_CRUSH = 16,
    CG_OBIT_MOD_CRUSH_TANK = 17,
    CG_OBIT_MOD_CRUSH_JEEP = 18,
    CG_OBIT_MOD_FALLING = 20,
    CG_OBIT_MOD_SUICIDE = 21,
    CG_OBIT_MOD_DIED = 22,
    CG_OBIT_MOD_BINOCULARS = 26
};

#define CG_OBITUARY_ICON_SCALE 1.4f
#define CG_OBITUARY_WIDE_ICON_SCALE 2.8f
#define CG_OBITUARY_CENTERPRINT_Y 390.0f
#define CG_OBITUARY_CENTERPRINT_CHAR_WIDTH 9.6f

/* Q3 cg_event.c CG_Obituary shape. The kill icon and its width come from the
 * means of death (flagged) or the weapon (unflagged); the weapon path leaves
 * the switch value 0 (0x30022347). */
void CG_Obituary(centity_t *self)
{
    int target;
    int attacker;
    int mod;
    int deathType;
    const char *killIcon;
    float iconWidth;
    vec4_t attackerColor;
    vec4_t targetColor;
    vec4_t iconColor;
    char targetName[CG_OBITUARY_COLORED_NAME_SIZE];
    char attackerName[CG_OBITUARY_COLORED_NAME_SIZE];
    clientInfo_t *ci;
    clientInfo_t *ca;
    const char *s;

    iconWidth = CG_OBITUARY_ICON_SCALE;
    attackerColor[0] = 1.0f;
    attackerColor[1] = 1.0f;
    attackerColor[2] = 1.0f;
    attackerColor[3] = 1.0f;
    targetColor[0] = 1.0f;
    targetColor[1] = 1.0f;
    targetColor[2] = 1.0f;
    targetColor[3] = 1.0f;
    iconColor[0] = 1.0f;
    iconColor[1] = 1.0f;
    iconColor[2] = 1.0f;
    iconColor[3] = 1.0f;
    target = self->currentState.vehicleEntityNum;
    attacker = self->currentState.compassBlipIndex;
    mod = self->currentState.eventParm;

    if (mod & CG_OBITUARY_MOD_FLAG) {
        deathType = mod & ~CG_OBITUARY_MOD_FLAG;
        killIcon = "killIconDied";
    } else {
        const weaponInfo_t *weap = BG_GetInfoForWeapon(mod);

        deathType = 0;
        if (weap->killIcon[0]) {
            killIcon = weap->killIcon;
            if (weap->wideKillIcon) {
                iconWidth = CG_OBITUARY_WIDE_ICON_SCALE;
            }
        } else {
            killIcon = "killIconDied";
        }
    }

    switch (deathType) {
    case CG_OBIT_MOD_MELEE:
        killIcon = "killIconMelee";
        iconWidth = CG_OBITUARY_ICON_SCALE;
        break;
    case CG_OBIT_MOD_BINOCULARS:
        killIcon = "gfx/icons/hud@bino_owned";
        iconWidth = CG_OBITUARY_ICON_SCALE;
        break;
    case CG_OBIT_MOD_ARTILLERY:
        killIcon = "gfx/icons/hud@artillery";
        iconWidth = CG_OBITUARY_ICON_SCALE;
        break;
    case CG_OBIT_MOD_HEADSHOT:
        killIcon = "killIconHeadShot";
        iconWidth = CG_OBITUARY_ICON_SCALE;
        break;
    case CG_OBIT_MOD_SUICIDE:
        killIcon = "killIconSuicide";
        iconWidth = CG_OBITUARY_ICON_SCALE;
        break;
    case CG_OBIT_MOD_FALLING:
        killIcon = "killIconFalling";
        iconWidth = CG_OBITUARY_ICON_SCALE;
        break;
    case CG_OBIT_MOD_CRUSH:
        killIcon = "killIconCrush";
        iconWidth = CG_OBITUARY_ICON_SCALE;
        break;
    case CG_OBIT_MOD_CRUSH_TANK:
        killIcon = "killIconCrushTank";
        iconWidth = CG_OBITUARY_ICON_SCALE;
        break;
    case CG_OBIT_MOD_CRUSH_JEEP:
        killIcon = "killIconCrushJeep";
        iconWidth = CG_OBITUARY_ICON_SCALE;
        break;
    case CG_OBIT_MOD_DROWN:
        killIcon = "killIconDrown";
        iconWidth = CG_OBITUARY_ICON_SCALE;
        break;
    case CG_OBIT_MOD_DIED:
        killIcon = "killIconDied";
        iconWidth = CG_OBITUARY_ICON_SCALE;
        break;
    }

    if (target < 0 || target >= CG_OBITUARY_MAX_CLIENTS) {
        CG_Error("CG_Obituary: target out of range");
    }
    ci = &bgs.clientinfo[target];
    if (!ci->infoValid) {
        return;
    }
    Q_strncpyz(targetName, ci->name, CG_OBITUARY_NAME_SIZE);
    
    strcat(targetName, "^7");
    CG_DrawScoreboard_GetTeamColor(ci->obituaryTeam, targetColor);

    if (!bgs.clientinfo[cg.clientNum].infoValid) {
        return;
    }

    if (attacker >= 0 && attacker < CG_OBITUARY_MAX_CLIENTS) {
        ca = &bgs.clientinfo[attacker];
        if (!ca->infoValid) {
            return;
        }
        Q_strncpyz(attackerName, ca->name, CG_OBITUARY_NAME_SIZE);
        
        strcat(attackerName, "^7");
        CG_DrawScoreboard_GetTeamColor(ca->obituaryTeam, attackerColor);
        if (target == cg.snap->ps.psClientNum) {
            Q_strncpyz(cg.killerName, attackerName, CG_OBITUARY_NAME_SIZE);
            
        }
    } else {
        attacker = CG_OBITUARY_WORLD_ATTACKER;
        ca = NULL;
        attackerName[0] = 0;
    }

    if (attacker == target) {
        attackerName[0] = 0;
    } else if (attacker == cg.snap->ps.psClientNum &&
               !(cg.snap->ps.playerStateFlags & CG_OBITUARY_CENTERPRINT_SUPPRESS_FLAG)) {
        /* 0x30022567: retail reads the attacker team without a NULL test; the
         * world-attacker path cannot reach here. */
        if (ca->obituaryTeam != TEAM_FREE && ci->obituaryTeam == ca->obituaryTeam) {
            s = va("CGAME_YOUKILLED\x15^1%%s^7 %s\x14%s", targetName, "CGAME_TEAMMATE");
        } else {
            s = va("CGAME_YOUKILLED\x15%s", targetName);
        }
        CG_PriorityCenterPrint(s, CG_OBITUARY_CENTERPRINT_Y, CG_OBITUARY_CENTERPRINT_CHAR_WIDTH,
                               CG_OBITUARY_CENTERPRINT_PRIORITY);
    }

    CG_DeathMessage(attackerName, attackerColor, targetName, targetColor, killIcon, iconWidth,
                    CG_OBITUARY_ICON_SCALE, iconColor);
}
