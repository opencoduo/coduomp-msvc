// Source: uo_cgame_mp_x86.dll 0x30032ac0..0x30032c1e
//
// CG_PlayerSprites — per-frame dispatcher that selects and submits at most one
// floating head icon for a single rendered client entity (cent, arriving in ESI).
// It hands the actual render-entity build to CG_PlayerFloatSprite (0x30032910).
// CG_DebugArc is a
// sin/cos debug ring drawer that issues CG_ADD_DEBUG_LINE (trap 202) in a loop;
// it was reconstructed separately at 0x3001db70. This body has no trig, no loop,
// and no debug-line trap — it is a head-icon selector. The name here is derived
// from behavior (it builds head-icon sprites through CG_PlayerFloatSprite) and the
// icon shaders it chooses; the exact CoD symbol is unproven.
//
// Register-arg ABI: the subject entity is passed in ESI (MOV ESI,EAX at 0x30032ac2),
// modeled as the sole parameter `cent`. The function is caller-cleaned with a plain
// RET (no immediate); the pushed ECX at entry reserves one 4-byte stack local, which
// holds the icon `size` float (initialized to 0.0 at 0x30032ad8, set to 16.0 in the
// visibility-icon path). EBX/EDI/ESI/ECX save/restore and the several early RET exits
// are i386 calling-convention detail, expressed here as ordinary control flow.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/* Config-string base added to cent->currentState.headIconCsIndex before the
 * CG_ConfigString lookup that yields the visibility head-icon shader name (ADD
 * EAX,0x25 at 0x30032b30). The same +37 base is used by the sibling head-icon
 * builder at 0x300217ef. Exact CoD CS_* symbol unproven; the numeric offset is
 * proven. */
enum { CG_HEADICON_CONFIGSTRING_BASE = 37 };

/* Sprite scale (pixels) used for the visibility head icon (MOV [ESP+0xc],0x41800000
 * at 0x30032b55 == 16.0f). */
#define CG_HEADICON_SPRITE_SIZE 16.0f

/* Talk-balloon icon is drawn a little smaller: its scale is reduced by 5.0 before
 * rounding (FSUB [0x3007bde0] == 5.0f at 0x30032bff). */
#define CG_TALKBALLOON_SIZE_BIAS 5.0f

void CG_PlayerSprites(centity_t *cent)
{
    float size;
    int team;
    int localTeam;
    const char *name;
    qhandle_t shader;

    size = 0;
    if (!bgs.clientinfo[cent->currentState.clientNum].infoValid)
        return;
    team = bgs.clientinfo[cent->currentState.clientNum].team;

    if (!bgs.clientinfo[cg.snap->ps.psClientNum].infoValid)
        return;
    localTeam = bgs.clientinfo[cg.snap->ps.psClientNum].team;

    /* (1) Per-entity head icon, visible to its team (or to everyone / spectators). */
    if (cent->currentState.iHeadIcon) {
        if (!cent->currentState.headIconTeam || localTeam == TEAM_SPECTATOR ||
            cent->currentState.headIconTeam == localTeam) {
            name = CG_ConfigString(cent->currentState.iHeadIcon + CG_HEADICON_CONFIGSTRING_BASE);
            shader = trap_R_RegisterShader(name, R_IMAGE_TRACK_HUD);
            if (shader) {
                CG_PlayerFloatSprite(cent, shader, 0, 0);
                size = CG_HEADICON_SPRITE_SIZE;
            }
        }
    }

    /* (2) The followed kill-cam subject. */
    if (cent->currentState.number == cg.clientNum && cg.snap->ps.psClientNum != cg.clientNum) {
        CG_PlayerFloatSprite(cent, cgs.media.youInKillCamIcon, size, 1);
        return;
    }

    /* (3) Status head icons. */
    if (cent->currentState.eFlags & EF_HEADICON_DISCONNECTED) {
        CG_PlayerFloatSprite(cent, cgs.media.connectionShader, size, 0);
        return;
    }

    if (team != localTeam && localTeam != TEAM_SPECTATOR)
        return;

    if (cent->voiceChatTime > cg.time) {
        CG_PlayerFloatSprite(cent, cent->voiceChatIcon, size, 0);
        return;
    }

    if (cent->currentState.eFlags & EF_HEADICON_TALKING)
        CG_PlayerFloatSprite(cent, cgs.media.balloonShader, size - CG_TALKBALLOON_SIZE_BIAS, 0);
}
