// Source: uo_cgame_mp_x86.dll 0x3001a610..0x3001a7b7
//
// CG_DrawCrosshairNames — the classic idTech/CoD "draw the name of the player
// currently under the crosshair" HUD element. When enabled, it refreshes the
// crosshair target, computes a fade color (so the name lingers briefly after the
// target is lost), tints the name by the target's health when that health is known
// for the same entity (green->yellow->red), and draws the cleaned display name.
//
// There is no
// weapon-name and no "back(ground)" here: the body reads the crosshair-entity
// globals (cg.crosshairClientNum/cg.crosshairClientTime, written by
// CG_ScanForCrosshairEntity 0x3001a4d0, which it calls first), fetches that
// client's display name out of bgs.clientinfo[], and issues the 2D-text draw
// trap CG_R_TEXT_PAINT. The Mac cgame symbol CG_DrawCrosshairNames has the exact
// same five named direct callees, resolving the source name as well as the role.
//
// Machine-code trace (0x3001a610..0x3001a7b6):
//   MOV EAX,[0x3044fa8c]; TEST; JL exit        ; cg_drawCrosshair.integer < 0 -> off
//   MOV EAX,[0x3045788c]; TEST; JZ exit        ; cg_drawCrosshairNames.integer == 0 -> off
//   MOV EAX,[0x304831c0]; TEST; JNZ exit        ; view-state flag set -> off
//   CALL 0x3001a4d0                             ; CG_ScanForCrosshairEntity()
//   MOV EDX,[0x3048adf0]; MOV ECX,0x96; CALL 0x3001d200  ; CG_FadeColor(cg.crosshairClientTime, 150)
//   TEST EDI,EDI; JZ exit                       ; fade expired / not started -> nothing to draw
//   MOV EAX,[0x3048adec]; CMP EAX,0x40; JG exit ; cg.crosshairClientNum > MAX_CLIENTS(64) -> off
//   ECX = cg.snap->ps.psClientNum (*0x4d0 index into bgs.clientinfo)
//   local.infoValid==0 || local.team==0 -> exit
//   crosshair.infoValid==0 -> exit
//   if (local.team != 3 && crosshair.team != local.team) exit  ; team gate
//   name = Q_CleanStr(va("%s", crosshair.name)); if empty -> exit
//   compose RGBA color; draw via trap_R_Text_Paint.
//
// The team gate: team==3 is the "see everyone" case (FFA / spectator); otherwise
// the target must share the local player's team for the name to show — the standard
// team-crosshair-name behavior.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_DrawCrosshairNames(void)
{
    float *color;
    team_t team;
    char *name;
    float frac;
    vec4_t textColor;

    if (cg_drawCrosshair.integer < 0) {
        return;
    }
    if (!cg_drawCrosshairNames.integer) {
        return;
    }
    if (cg.renderingThirdPerson) {
        return;
    }

    CG_ScanForCrosshairEntity();

    color = CG_FadeColor(cg.crosshairClientTime, 150);
    if (!color) {
        return;
    }
    /* Retail admits index MAX_CLIENTS (signed JG); see the stock invariant. */
    if (cg.crosshairClientNum > MAX_CLIENTS) {
        return;
    }

    if (!bgs.clientinfo[cg.snap->ps.psClientNum].infoValid) {
        return;
    }
    team = bgs.clientinfo[cg.snap->ps.psClientNum].team;
    if (team == TEAM_FREE) {
        return;
    }
    if (!bgs.clientinfo[cg.crosshairClientNum].infoValid) {
        return;
    }
    if (team != TEAM_SPECTATOR && bgs.clientinfo[cg.crosshairClientNum].team != team) {
        return;
    }

    /* 0x3001a6bc: the name address is formed in EAX before the va call. */
    name = bgs.clientinfo[cg.crosshairClientNum].name;
    name = va("%s", name);
    if (!name || !name[0]) {
        return;
    }
    Q_CleanStr(name);

    if (cg.crosshairClientNum == cg.crosshairHealthEntNum) {
        frac = cg.crosshairHealth * 0.01f;
        if (frac > 1.0f) {
            frac = 1.0f;
        } else if (frac < 0.0f) {
            frac = 0.0f;
        }
        textColor[2] = 0.0f;
        if (frac > 0.5) {
            textColor[0] = (1.0f - frac) * 2;
            textColor[1] = 1.0f;
        } else {
            textColor[0] = 1.0f;
            textColor[1] = frac * 2;
        }
    } else {
        textColor[0] = 1.0f;
        textColor[2] = 1.0f;
        textColor[1] = 1.0f;
    }
    textColor[3] = color[3] * 0.6f;

    trap_R_Text_Paint(345.0f, 217.0f, 0, 0.25f, textColor, name, 0, 0, 3);
}

