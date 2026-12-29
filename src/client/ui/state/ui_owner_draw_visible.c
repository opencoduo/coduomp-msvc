#include "../module/ui_functions.h"

enum {
    UI_SHOW_LEADER = 0x0001,
    UI_SHOW_NOTLEADER = 0x0002,
    UI_SHOW_FAVORITESERVERS = 0x0004,
    UI_SHOW_NEWHIGHSCORE = 0x0020,
    UI_SHOW_DEMOAVAILABLE = 0x0040,
    UI_SHOW_NEWBESTTIME = 0x0080,
    UI_SHOW_FFA = 0x0100,
    UI_SHOW_NOTFFA = 0x0200,
    UI_SHOW_NOTFAVORITESERVERS = 0x1000
};

// Source: uo_ui_mp_x86.dll 0x4000b050..0x4000b208
// Exact same-module PPC symbol: UI_OwnerDrawVisible.
qboolean UI_OwnerDrawVisible(int32_t ownerDrawFlags)
{
    qboolean visible = qtrue;

    while (ownerDrawFlags != 0) {
        if ((ownerDrawFlags & UI_SHOW_FFA) != 0) {
            if (Q_stricmp(UI_Cvar_VariableString("g_gametype"), "dm") != 0) {
                visible = qfalse;
            }
            ownerDrawFlags &= ~UI_SHOW_FFA;
        }
        if ((ownerDrawFlags & UI_SHOW_NOTFFA) != 0) {
            if (Q_stricmp(UI_Cvar_VariableString("g_gametype"), "dm") == 0) {
                visible = qfalse;
            }
            ownerDrawFlags &= ~UI_SHOW_NOTFFA;
        }
        if ((ownerDrawFlags & UI_SHOW_LEADER) != 0) {
            if (!uiInfo.teamLeader) {
                visible = qfalse;
            } else if (ui_selectedPlayer.integer < uiInfo.myTeamCount &&
                       uiInfo.teamClientNums[ui_selectedPlayer.integer] == uiInfo.playerNumber) {
                visible = qfalse;
            }
            ownerDrawFlags &= ~UI_SHOW_LEADER;
        }
        if ((ownerDrawFlags & UI_SHOW_NOTLEADER) != 0) {
            if (uiInfo.teamLeader) {
                if (!(ui_selectedPlayer.integer < uiInfo.myTeamCount &&
                      uiInfo.teamClientNums[ui_selectedPlayer.integer] == uiInfo.playerNumber)) {
                    visible = qfalse;
                }
            }
            ownerDrawFlags &= ~UI_SHOW_NOTLEADER;
        }
        if ((ownerDrawFlags & UI_SHOW_FAVORITESERVERS) != 0) {
            if (ui_netSource.integer != LAN_SERVER_SOURCE_FAVORITES) {
                visible = qfalse;
            }
            ownerDrawFlags &= ~UI_SHOW_FAVORITESERVERS;
        }
        if ((ownerDrawFlags & UI_SHOW_NOTFAVORITESERVERS) != 0) {
            if (ui_netSource.integer == LAN_SERVER_SOURCE_FAVORITES) {
                visible = qfalse;
            }
            ownerDrawFlags &= ~UI_SHOW_NOTFAVORITESERVERS;
        }
        if ((ownerDrawFlags & UI_SHOW_NEWHIGHSCORE) != 0) {
            if (uiInfo.newHighScoreTime <
                uiInfo.uiDC.realTime) {
                visible = qfalse;
            } else if (uiInfo.soundHighScore) {
                if (trap_Cvar_VariableValue("sv_killserver") == 0) {
                    trap_MSS_PlayLocalSoundAlias(uiInfo.newHighScoreSound);
                    uiInfo.soundHighScore = qfalse;
                }
            }
            ownerDrawFlags &= ~UI_SHOW_NEWHIGHSCORE;
        }
        if ((ownerDrawFlags & UI_SHOW_NEWBESTTIME) != 0) {
            if (uiInfo.newBestTime <
                uiInfo.uiDC.realTime) {
                visible = qfalse;
            }
            ownerDrawFlags &= ~UI_SHOW_NEWBESTTIME;
        }
        if ((ownerDrawFlags & UI_SHOW_DEMOAVAILABLE) != 0) {
            if (!uiInfo.demoAvailable) {
                visible = qfalse;
            }
            ownerDrawFlags &= ~UI_SHOW_DEMOAVAILABLE;
        } else {
            /* Retail (0xb050) leaves the loop on any flag it does not handle. */
            ownerDrawFlags = 0;
        }
    }

    return visible;
}
