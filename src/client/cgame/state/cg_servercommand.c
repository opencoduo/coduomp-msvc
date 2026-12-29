// Source: uo_cgame_mp_x86.dll 0x3003ac90..0x3003b37c
// CG_ServerCommand — dispatch one compact, single-byte reliable server command.

#include "../client_recovered.h"

#include <stdlib.h>
#include <string.h>

/* Retained trap veneers (module/ui_display_context_traps.c); LTCG inlines them
 * here. Calling them, not open-coded syscalls, gives retail's argument order
 * (CG_Argv runs before the literal push) and keeps the "h"/"i" chat cases as
 * two copies. */

void CG_ServerCommand(void)
{
    char name[150];
    const char *text;
    int value;
    int i;

    /* 0x3003ac9d: the command byte is read into the shared argv scratch. */
    /* 0x3003acb8: MOVSX of the command byte; bytes above 'v' go to the
     * default; the index table at 0x3003b3f0 sends 0 to the silent return. */
    switch (CG_Argv(0)[0]) {
    case '\0':
        return;
    case 'a':
        CG_SelectWeaponIndex(atoi(CG_Argv(1)));
        return;
    case 'b':
        CG_ParseScores();
        return;
    case 'c':
        CG_BoldGameMessage(CG_TranslateMessage(CG_Argv(1), "announcement message"));
        return;
    case 'd':
        CG_ConfigStringModified();
        return;
    case 'e':
    case 'f':
        CG_GameMessage(CG_TranslateMessage(CG_Argv(1), "game message"));
        return;
    case 'g':
        CG_PlayClientSoundAliasByName(cgs.media.soundGameMessage);
        CG_BoldGameMessage(CG_TranslateMessage(CG_Argv(1), "bold game message"));
        return;
    case 'h':
        if (cg_teamChatsOnly.integer) {
            return;
        }
        /* Chat lines are localized without CG_TranslateMessage's binding
         * substitution. */
        text = trap_SE_LocalizeMessage(CG_Argv(1), "chat message");
        CG_PlayClientSoundAliasByName(cgs.media.talkSound);
        Q_strncpyz(name, text, sizeof(name));
        CG_RemoveChatEscapeChar(name);
        CG_AddToTeamChat(name);
        CG_Printf("%s\n", name);
        return;
    case 'i':
        text = trap_SE_LocalizeMessage(CG_Argv(1), "team chat message");
        CG_PlayClientSoundAliasByName(cgs.media.talkSound);
        Q_strncpyz(name, text, sizeof(name));
        CG_RemoveChatEscapeChar(name);
        CG_AddToTeamChat(name);
        CG_Printf("%s\n", name);
        return;
    case 'j':
        CG_VoiceChat(0);
        return;
    case 'k':
        CG_VoiceChat(1);
        return;
    case 'l':
        CG_VoiceChat(2);
        return;
    case 'm':
        cgs.complaintEndTime = cg.time + 20000;
        cgs.complaintClientNum = atoi(CG_Argv(1));
        if (cgs.complaintClientNum < 0) {
            cgs.complaintEndTime = cg.time + 10000;
        }
        return;
    case 'n':
        CG_MapRestart(qtrue);
        return;
    case 'o':
        trap_MSS_PlayMusicAlias(trap_Com_PickSoundAlias(CG_Argv(1), vec3_origin));
        return;
    case 'p':
        trap_MSS_StopMusic(atoi(CG_Argv(1)));
        return;
    case 'q':
        value = atoi(CG_Argv(2));
        trap_MSS_FadeAllSounds(atof(CG_Argv(1)), value);
        return;
    case 'r':
        CG_ReverbCmd();
        return;
    case 's':
        CG_LocalSound();
        return;
    case 'S':
        CG_LocalAnnouncerSound();
        return;
    case 't':
        CG_OpenScriptMenu();
        return;
    case 'u':
        CG_CloseScriptMenu();
        return;
    case 'v':
        Q_strncpyz(name, CG_Argv(1), sizeof(name));
        trap_Cvar_Set(name, CG_Argv(2));
        return;
    case 'B':
        CG_MapRestart(qfalse);
        return;
    case 'C':
        trap_Cvar_VariableStringBuffer("cg_autodemo", name, 2);
        if (atoi(name) != 1) {
            return;
        }
        trap_Cvar_VariableStringBuffer("name", name, 32);
        CG_RemoveNonAlphaNumChars(name);
        trap_ExecuteString(va("record %s-%s", trap_DateTimeStamp(), name));
        return;
    case 'D':
        trap_Cvar_VariableStringBuffer("cg_autodemo", name, 2);
        if (atoi(name) == 1) {
            trap_ExecuteString("stoprecord");
        }
        return;
    case 'E':
        trap_Cvar_VariableStringBuffer("cg_autoscreenshot", name, 2);
        if (atoi(name) != 1) {
            return;
        }
        trap_Cvar_VariableStringBuffer("name", name, 32);
        CG_RemoveNonAlphaNumChars(name);
        trap_ExecuteString(va("screenshotJPEG %s-%s", trap_DateTimeStamp(), name));
        return;
    case 'F':
        CG_RewindFx(atoi(CG_Argv(1)));
        return;
    default:
        CG_Printf("Unknown client game command: %s\n", CG_Argv(0));
        value = trap_Argc();
        if (value > 1) {
            CG_Printf("Arguments(%i):", value - 1);
            for (i = 1; i < value; i++) {
                CG_Printf(" %s", CG_Argv(i));
            }
            CG_Printf("\n");
        }
        return;
    }
}
