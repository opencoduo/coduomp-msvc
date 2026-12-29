#ifndef SERVER_COMMANDS_C_DECLS
#define SERVER_COMMANDS_C_DECLS
#include "cgame.h"

#include "reference_client_crt.h"
#include "console.h"
#include "../renderer/renderer_api.h"
#include "qcommon/fx_types.h"

#include <stdlib.h>
#include <string.h>

enum {
    CL_RELIABLE_COMMAND_MASK = CODUO_RELIABLE_COMMAND_COUNT - 1,
    CL_BIG_CONFIG_STRING_CAPACITY = 8192,
    CL_CONFIGSTRING_SYSTEMINFO = 1,
    CL_SERVER_COMMAND_CONFIGSTRING = 'd',
    CL_SERVER_COMMAND_DISCONNECT = 'w',
    CL_SERVER_COMMAND_BIG_CONFIG_START = 'x',
    CL_SERVER_COMMAND_BIG_CONFIG_CONTINUE = 'y',
    CL_SERVER_COMMAND_BIG_CONFIG_END = 'z',
    CL_SERVER_COMMAND_RESET_B = 'B',
    CL_SERVER_COMMAND_RESET_N = 'n'
};
#endif /* SERVER_COMMANDS_C_DECLS */

#if !defined(SERVER_COMMANDS_C_PIECE) || SERVER_COMMANDS_C_PIECE == 1
/* Original 0x005d06e0..0x005d26df. The x/y/z server commands build one
 * complete "d index value" command here before normal command processing.
 * Quake 3 cl_cgame.c's static bigConfigString: retail keeps it in cl_cgame's uninitialized static region. */
static char bigConfigString[CL_BIG_CONFIG_STRING_CAPACITY];

/* Original Win32 pointer 0x04958194 (defined in cl_main); nonzero prints every consumed reliable
 * server command before it is interpreted. */
extern cvar_t *cl_showServerCommands;

/* Source: CoDUOMP.exe 0x004011c0..0x00401222.
 * Name and signature: exact same-module Mac symbol CL_GetUserCmd; the cgame
 * syscall caller at 0x00403468 proves commandNumber followed by the output
 * usercmd_t pointer. */
qboolean CL_GetUserCmd(int32_t commandNumber, usercmd_t *command)
{
    if (commandNumber > cl.cmdNumber) {
        Com_Error(ERR_DROP,
                  "\x15" "CL_GetUserCmd: %i >= %i",
                  commandNumber, cl.cmdNumber);
    }

    if (commandNumber <=
        cl.cmdNumber - CODUO_USERCMD_BACKUP_COUNT) {
        return qfalse;
    }

    *command =
        cl.cmds[
            commandNumber & (CODUO_USERCMD_BACKUP_COUNT - 1)];
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00401230..0x00401235.
 * Name and signature: exact same-module Mac symbol
 * CL_GetCurrentCmdNumber. */
int32_t CL_GetCurrentCmdNumber(void)
{
    return cl.cmdNumber;
}
#endif

#if !defined(SERVER_COMMANDS_C_PIECE) || SERVER_COMMANDS_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00401480..0x00401623.
 * Name: exact same-module Mac symbol CL_ConfigstringModified. */
void CL_ConfigstringModified(void)
{
    const int32_t index = coduo_crt_atoi(Cmd_Argv(1));
    const char *newString;
    const char *oldString;
    gameState_t oldState;
    int32_t configString;

    if (index < 0 || index >= MAX_CONFIGSTRINGS) {
        Com_Error(ERR_DROP,
                  "\x15" "configstring > MAX_CONFIGSTRINGS");
    }

    newString = Cmd_Argv(2);

    oldString =
        &cl.gameState.stringData[cl.gameState.stringOffsets[index]];
    if (strcmp(oldString, newString) == 0)
        return;

    oldState = cl.gameState;
    memset(&cl.gameState, 0, sizeof(cl.gameState));
    cl.gameState.dataCount = 1;

    for (configString = 0;
         configString < MAX_CONFIGSTRINGS;
         ++configString) {
        const char *value;
        int32_t len;

        if (configString == index) {
            value = newString;
        } else {
            value = &oldState.stringData[
                oldState.stringOffsets[configString]];
        }

        if (!value[0])
            continue;

        len = (int32_t)strlen(value);
        if (len + 1 + cl.gameState.dataCount > (int32_t)sizeof(cl.gameState.stringData)) {
            Com_Error(ERR_DROP,
                      "\x15" "MAX_GAMESTATE_CHARS exceeded");
        }

        cl.gameState.stringOffsets[configString] =
            cl.gameState.dataCount;
        memcpy(cl.gameState.stringData + cl.gameState.dataCount,
               value, len + 1);
        cl.gameState.dataCount += len + 1;
    }

    if (index == CL_CONFIGSTRING_SYSTEMINFO)
        CL_SystemInfoChanged();
}

/* Source: CoDUOMP.exe 0x00401630..0x00401944.
 * its switch
 * tables at 0x00401948 and 0x00401964, and exact strings at
 * 0x0058e9c9..0x0058eac8.
 * Name and return type: exact same-module Mac symbol CL_GetServerCommand;
 * the cgame syscall caller proves the command-number argument. */
qboolean CL_GetServerCommand(int32_t serverCommandNumber)
{
    const char *command;
    const char *commandName;
    int32_t commandIndex;

    if (serverCommandNumber <=
        clc.serverCommandSequence - CODUO_RELIABLE_COMMAND_COUNT) {
        if (clc.demoPlayback != qfalse)
            return qfalse;

        Com_Printf("===== CL_GetServerCommand =====\n");
        Com_Printf("serverCommandNumber: %d\n",
                   serverCommandNumber & CL_RELIABLE_COMMAND_MASK);
        for (commandIndex = 0;
             commandIndex < CODUO_RELIABLE_COMMAND_COUNT;
             ++commandIndex) {
            Com_Printf(
                "cmd %5d: %s\n", commandIndex,
                clc.serverCommands[
                    commandIndex & CL_RELIABLE_COMMAND_MASK]);
        }
        Com_Error(
            ERR_DROP,
            "\x15" "CL_GetServerCommand: "
            "\x14" "EXE_ERR_RELIABLE_CYCLED_OUT");
    }

    if (serverCommandNumber > clc.serverCommandSequence) {
        Com_Error(
            ERR_DROP,
            "\x15" "CL_GetServerCommand: "
            "\x14" "EXE_ERR_NOT_RECEIVED");
    }

    clc.lastExecutedServerCommand = serverCommandNumber;
    command =
        clc.serverCommands[
            serverCommandNumber & CL_RELIABLE_COMMAND_MASK];

    if (cl_showServerCommands->integer != 0) {
        Com_DPrintf("serverCommand: %i : %s\n",
                    serverCommandNumber, command);
    }

    /* Retail 0x004017bd rescans the joined big configstring here, after
     * the debug print, as Quake 3's rescan label does. */
process_command:
    Cmd_TokenizeString(command);
    commandName = Cmd_Argv(0);

    /* Retail 0x00401710 sign-extends the leading character. */
    switch (commandName[0]) {
    case CL_SERVER_COMMAND_DISCONNECT: {
        if (Cmd_Argc() >= 2) {
            /* Retail passes the translated text to Com_Error as its format. */
            Com_Error(ERR_SERVER_DISCONNECT, va(SEH_SafeTranslateString("EXE_SERVERDISCONNECTREASON"), SEH_SafeTranslateString(Cmd_Argv(1))));
        } else {
            Com_Error(ERR_SERVER_DISCONNECT,
                      "EXE_SERVER_DISCONNECTED");
        }
        /* The retail fallthrough is unreachable when Com_Error unwinds. */
        /* fall through */
    }

    case CL_SERVER_COMMAND_BIG_CONFIG_START: {
        const char *value;
        const char *index;

        Cmd_TokenizeString2(command, 3);
        value = Cmd_Argv(2);
        index = Cmd_Argv(1);
        Com_sprintf(
            bigConfigString, sizeof(bigConfigString),
            "d %s %s", index, value);
        break;
    }

    case CL_SERVER_COMMAND_BIG_CONFIG_CONTINUE: {
        const char *fragment;

        Cmd_TokenizeString2(command, 3);
        fragment = Cmd_Argv(2);
        if (strlen(bigConfigString) + strlen(fragment) >=
            sizeof(bigConfigString)) {
            Com_Error(ERR_DROP,
                      "\x15" "bcs exceeded BIG_INFO_STRING");
        }
        strcat(bigConfigString, fragment);
        break;
    }

    case CL_SERVER_COMMAND_BIG_CONFIG_END: {
        const char *fragment;

        Cmd_TokenizeString2(command, 3);
        fragment = Cmd_Argv(2);
        if (strlen(bigConfigString) + strlen(fragment) + 1 >=
            sizeof(bigConfigString)) {
            Com_Error(ERR_DROP,
                      "\x15" "bcs exceeded BIG_INFO_STRING");
        }
        strcat(bigConfigString, fragment);
        command = bigConfigString;
        goto process_command;
    }

    case CL_SERVER_COMMAND_CONFIGSTRING:
        Cmd_TokenizeString2(command, 3);
        CL_ConfigstringModified();
        Cmd_TokenizeString2(command, 3);
        return qtrue;

    case CL_SERVER_COMMAND_RESET_B:
    case CL_SERVER_COMMAND_RESET_N:
        Con_ClearNotify();
        Con_ClearSubtitles();
        memset(cl.cmds, 0, sizeof(cl.cmds));
        /* Retail 0x00401937 calls export slot 28 (+0x70), ClearFlares. */
        re.ClearFlares();
        return qtrue;

    default:
        return qtrue;
    }

    /* Retail 0x004018dc: the big-configstring fragments share this exit
     * with the cycled-out demo return. */
    return qfalse;
}
#endif
