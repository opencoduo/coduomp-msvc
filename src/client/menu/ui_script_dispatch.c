#include "ui_runtime.h"

#include "ui_parse.h"

#include <string.h>

enum {
    UI_SCRIPT_COMMAND_COUNT = 30
};

/*
 * Complete menu-script dispatch subsystem.  The authoritative Windows bodies
 * are instruction-identical after rebasing calls, the display context, the
 * command table, the command count, and the compiler's security cookie:
 *
 *                                  cgame       UI
 * Item_RunScript                   0x300526e0  0x40014230
 * command table                    0x3008acc0  0x400405b8
 * command count                    0x3008adb0  0x400406a8
 *
 * Both supporting Mac modules export Item_RunScript and the same Script_*
 * handlers.  The table and its separately loaded count remain writable
 * initialized data, as in both original PE32 modules.
 */
/* Quake 3 ui_shared.c defines the command table and its count just before
 * Item_RunScript: the names end the Script_* string run in retail .rdata (ui
 * 0x40035498..). Retail .data still has them directly before g_bindings
 * (cgame 0x3008acc0, ui 0x400405b8): no initialized object is defined
 * between here and ui_bindings.c. */
commandDef_t commandList[UI_SCRIPT_COMMAND_COUNT] = {
    { "fadein", Script_FadeIn },
    { "fadeout", Script_FadeOut },
    { "show", Script_Show },
    { "hide", Script_Hide },
    { "setcolor", Script_SetColor },
    { "open", Script_Open },
    { "openforgametype", Script_OpenForGameType },
    { "closeforgametype", Script_CloseForGameType },
    { "conditionalopen", Script_ConditionalOpen },
    { "close", Script_Close },
    { "ingameopen", Script_InGameOpen },
    { "ingameclose", Script_InGameClose },
    { "setasset", Script_SetAsset },
    { "setbackground", Script_SetBackground },
    { "setitemcolor", Script_SetItemColor },
    { "setteamcolor", Script_SetTeamColor },
    { "setfocus", Script_SetFocus },
    { "setplayermodel", Script_SetPlayerModel },
    { "setplayerhead", Script_SetPlayerHead },
    { "transition", Script_Transition },
    { "setcvar", Script_SetCvar },
    { "exec", Script_Exec },
    { "execOnCvarStringValue", Script_ExecOnCvarStringValue },
    { "execOnCvarIntValue", Script_ExecOnCvarIntValue },
    { "execOnCvarFloatValue", Script_ExecOnCvarFloatValue },
    { "play", Script_Play },
    { "orbit", Script_Orbit },
    { "addlistitem", Script_AddListItem },
    { "getautoupdate", Script_GetAutoUpdate },
    { "scriptmenuresponse", Script_ScriptMenuResponse }
};
int scriptCommandCount = UI_SCRIPT_COMMAND_COUNT;


void Item_RunScript(itemDef_t *item, const char *s)
{
    char script[1024], *p;
    int i;
    qboolean bRan;

    memset(script, 0, sizeof(script));
    if (item && s && s[0]) {
        Q_strcat(script, 1024, s);
        p = script;
        while (1) {
            const char *command;

            /* expect command then arguments, ; ends command, NULL ends script */
            if (!String_Parse(&p, &command)) {
                return;
            }

            if (command[0] == ';' && command[1] == '\0') {
                continue;
            }

            bRan = qfalse;
            for (i = 0; i < scriptCommandCount; i++) {
                if (Q_stricmp(command, commandList[i].name) == 0) {
                    (commandList[i].handler(item, &p));
                    bRan = qtrue;
                    break;
                }
            }
            /* not in our auto list, pass to handler */
            if (!bRan) {
                DC->runScript(&p);
            }
        }
    }
}
