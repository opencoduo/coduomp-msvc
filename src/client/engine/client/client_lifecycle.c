#ifndef CLIENT_LIFECYCLE_C_DECLS
#define CLIENT_LIFECYCLE_C_DECLS
#include "cgame.h"
#include "reference_client_crt.h"
#include "cinematic.h"
#include "console.h"
#include "debug_lines.h"
#include "server_browser.h"

#include "../effects/fx_api.h"
#include "../effects/fx_runtime.h"
#include "qcommon/q_string.h"
#include "qcommon/net_compare.h"
#include "filesystem/filesystem.h"
#include "../math/vector_math.h"
#include "qcommon/hunk.h"
#include "qcommon/com_config.h"
#include "../platform/crt_boundary.h"
#include "../platform/pbsdk.h"
#include "../renderer/renderer_api.h"
#include "../renderer/renderer_cvars.h"
#include "../server/server.h"
#include "../sound/sound_system.h"
#include "../system_event.h"
#include "../system_platform.h"
#include "../ui/ui_client_state.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    CL_CONCAT_ARGS_CAPACITY = 1024,
    CL_LOCAL_CONNECT_RESEND_TIME = -3000,
    CL_LOCAL_PACKET_SEND_TIME = -9999,
    CL_AUTHORIZE_SERVER_PORT = 20600,
    CL_CDKEY_CHECKED_LENGTH = 16,
    CL_CDKEY_CHECKSUM_LENGTH = 4,
    CL_CDKEY_AUTH_BUFFER_SIZE = 64,
    CL_CDKEY_AUTH_COPY_LIMIT = 32,
    CL_PURE_COMMAND_FIRST_CHAR_DELTA = 13,
    CL_RCON_PACKET_CAPACITY = 1024,
    CL_RCON_CONNECTIONLESS_MARKER_SIZE = sizeof(int32_t),
    CL_FIRST_COMMAND_ARGUMENT = 1,
    CL_SETENV_ASSIGNMENT_CAPACITY = 1024,
    CL_VOICE_CHAT_COMMAND_CAPACITY = 16,
    CL_DEFAULT_SERVER_PORT = 28960,
    CL_CONNECT_ARGUMENT_COUNT = 2,
    CL_CONNECT_SERVER_ARGUMENT = 1,
    CL_CONNECT_INITIAL_RESEND_TIME = -99999,
    CL_SETENV_NAME_ARGUMENT = 1,
    CL_SETENV_FIRST_VALUE_ARGUMENT = 2,
    CL_VOICE_CHAT_TEXT_CAPACITY = 32,
    CL_VOICE_CHAT_DELAY_MSEC = 250,
    CL_CONNECT_RESEND_MSEC = 3000,
    CL_CONNECT_PACKET_CAPACITY = 1024,
    CL_REF_PRINT_ORIGINAL_BUFFER_CAPACITY = 4096,
    CL_REF_PRINT_BUFFER_CAPACITY = 8192
};

#define CL_MAXPACKETS_DEFAULT_TEXT "30"
#define CL_RATE_DEFAULT_TEXT "25000"
#define CL_SNAPS_DEFAULT_TEXT "20"
#define CL_NOAUTOUPDATE_DEFAULT_TEXT "0"
/* NOT_FROM_ORIGINAL_SOURCE: tear down the non-stock isolated server-cache mod
 * at the client boundary shared by manual disconnects, connection errors,
 * demo transitions, and direct server switches. A crash leaves the cache
 * unmounted at the next process start. A graceful exit restores front-end
 * cvars and search paths immediately, then schedules config and hunk users at
 * the next safe command-buffer boundary. */
/* Source: CoDUOMP.exe 0x00416f40..0x00416fbe.
 * Name and two string arguments: exact same-module Mac symbol
 * CL_CDKeyValidate. The executable sign-extends each key byte before folding
 * it into the checksum, then uses a logical right shift. */
#define CL_CDKEY_CHECKSUM_POLYNOMIAL 0x14002u
#endif /* CLIENT_LIFECYCLE_C_DECLS */

#if !defined(CLIENT_LIFECYCLE_C_PIECE) || CLIENT_LIFECYCLE_C_PIECE == 1
/* Original Win32 clientStatic_t at 0x04ad3d60..0x04dc464b. */
clientStatic_t cls;
/* Quake 3 cl_main.c's globals that retail keeps in this unit's common group: clientActive_t
 * at 0x049581a0..0x04ad3cd3 and the cvar pointers proved by the Cvar_Get stores in CL_Init and Com_Init. */
/* Quake 3 cl_main.c's `cl_trn`, declared just before `cl` there and never registered or read (no "cl_trn" string
 * in CoD 1 or UO): retail's unreferenced cl_main word 0x04958198, key 255 between cl_showServerCommands (236) and
 * cl_languagetranslate (257). */
cvar_t *cl_trn;
clientActive_t cl;
cvar_t *cl_activeAction;
cvar_t *cl_freezeDemo;
cvar_t *cl_showTimeDelta;
cvar_t *cl_timeNudge;
cvar_t *cl_timedemo;
cvar_t *cl_nodelta;            /* original 0x0495818c */
cvar_t *cl_debugMove;          /* original 0x04e19980 */
cvar_t *cl_showServerCommands; /* original 0x04958194 */
cvar_t *cl_noprint;            /* original 0x04e1995c */
/* Source: CoDUOMP.exe 0x0389fce4 (.bss region 2: RtCW's `cvar_t *cl_shownet = NULL`). Registered as "cl_shownet"
 * by the client initialization path and consumed by message delta diagnostics. */
cvar_t *cl_shownet = NULL;
/* Quake 3's `vm_t *cgvm`: retail 0x04e19990 lies in this unit's common group, keyed between cl_shownuments and
 * cl_language. */
vm_t *cgvm;

/* Client cvar handles populated by CL_Init. These are native pointers; the
 * comments retain their original Win32 storage addresses for binary audits. */
cvar_t *cl_autocmd;
/* 0x04e19974 */
cvar_t *cl_timeout;
/* 0x04ad3cdc */
cvar_t *cl_shownuments;
/* 0x04e1998c */
cvar_t *cl_visibleClients;
/* 0x04dc8838 */
cvar_t *cl_showSend;
/* 0x04958074 */
cvar_t *rcon_client_password;
/* 0x04e199a4 */
cvar_t *cl_avidemo;
/* 0x04958084 */
cvar_t *cl_forceavidemo;
/* 0x04ad3cd8 */
cvar_t *rconAddress;
/* 0x04958080 */
cvar_t *cl_maxpackets;
/* 0x04df969c */
cvar_t *cl_packetdup;
/* 0x04dc8848 */
cvar_t *cl_sensitivity;
/* 0x04ad3cd4 */
cvar_t *cl_mouseAccel;
/* 0x04dc8850 */
cvar_t *cl_freelook;
/* 0x04e199a0 */
cvar_t *cl_showMouseRate;
/* 0x04dc8834 */
cvar_t *cl_allowDownload;
/* 0x04958070 */
cvar_t *cl_svAllowDownload;
/* 0x04e19998; cvar "sv_allowDownload", name order-chosen for the cl_main group order */
cvar_t *cl_wwwDownload;
/* 0x04dc883c */
cvar_t *cl_conXOffset;
/* 0x04958064 */
cvar_t *cl_inGameVideo;
/* 0x04e19958 */
cvar_t *m_pitch;
/* 0x04ad3ce4 */
cvar_t *m_yaw;
/* 0x04ad3ce0 */
cvar_t *m_forward;
/* 0x04dc8844 */
cvar_t *m_side;
/* 0x04e19960 */
cvar_t *m_filter;
/* 0x04e1996c */
cvar_t *cl_motdString;
/* 0x04df96a4 */
cvar_t *cl_ingame;
/* 0x04e19954 */
cvar_t *cl_waitForFire;
/* 0x04dc882c */
cvar_t *cl_updateavailable;
/* 0x04e1997c */
cvar_t *cl_updatefiles;
/* 0x04dc8828 */
cvar_t *cl_updateoldversion;
/* 0x04e19988 */
cvar_t *cl_updateversion;
/* 0x04e19970 */
cvar_t *cl_serverloadmap;
/* 0x04958190 */
cvar_t *cl_serverloadgametype;
/* 0x04e19940 */
cvar_t *cl_serverloadwaiting;
/* 0x04e19944 */
cvar_t *cl_announcerSounds;
/* 0x04dc884c */
cvar_t *cl_executeString;
/* 0x0495807c */
/* The effects and localization cvar handles are C common data of
 * this unit in retail: they sit among its cvars in the common block
 * (0x04958068..0x04e1999c, between cl_conXOffset and cl_freelook), not in the
 * C++ effects or localization units' per-unit .bss. */
cvar_t *fx_enable;
cvar_t *fx_draw;
cvar_t *fx_cull;
cvar_t *fx_cullscale;
cvar_t *fx_cullbias;
cvar_t *fx_freeze;
cvar_t *fx_debug;
cvar_t *fx_debugBolt;
cvar_t *fx_count;
cvar_t *cl_language;
cvar_t *cl_languagesavailable;
cvar_t *cl_languagetranslate;
cvar_t *cl_languagewarnings;
cvar_t *cl_languagewarningsaserrors;
/* Quake III cl_main.c `re`: retail allocates it at 0x049580a0 among this unit's common data. */
refexport_t re;

/* Source: CoDUOMP.exe 0x0040f920..0x0040f92a.
 * Name: exact same-module Mac symbol CL_CDDialog. The Windows implementation
 * defers presentation until CL_Frame can enter the UI safely. */
void CL_CDDialog(void)
{
    cls.cdDialogRequested = qtrue;
}
#endif

#if !defined(CLIENT_LIFECYCLE_C_PIECE) || CLIENT_LIFECYCLE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004104a0..0x004104c9.
 * Name and signature: exact same-module Mac symbol CL_ShutdownAll. */
void CL_ShutdownAll(void)
{
    CL_ShutdownCGame();
    CL_ShutdownUI();
    if (re.Shutdown != NULL)
        re.Shutdown(qfalse);

    cls.uiStarted = qfalse;
    cls.rendererStarted = qfalse;
}

/* Source: CoDUOMP.exe 0x004104d0..0x004105dc.
 * Name and signature: exact same-module Mac symbol
 * CL_MapLoading. This no-argument local-server transition is
 * distinct from CL_SetupForNewServerMap(mapName, gameType) at 0x00416fc0. */
void CL_MapLoading(void)
{
    if (com_cl_running->integer == 0)
        return;

    Con_Close();
    cls.keyCatchers = 0;

    if (cls.state >= CA_CONNECTED &&
        Q_stricmp(cls.serverName, "localhost") == 0) {
        cls.state = CA_CONNECTED;
        memset(cls.updateInfoString, 0, sizeof(cls.updateInfoString));
        memset(clc.serverMessage, 0, sizeof(clc.serverMessage));
        memset(&cl.gameState, 0, sizeof(cl.gameState));
        clc.lastPacketSentTime = CL_LOCAL_PACKET_SEND_TIME;
        SCR_UpdateScreen();
    } else {
        Cvar_Set("nextmap", "");
        CL_Disconnect(qtrue);

        Q_strncpyz(cls.serverName, "localhost",
                   sizeof(cls.serverName));
        cls.state = CA_CHALLENGING;
        cls.keyCatchers = 0;
        SCR_UpdateScreen();

        clc.connectTime = CL_LOCAL_CONNECT_RESEND_TIME;
        NET_StringToAdr(cls.serverName, &clc.serverAddress);
        CL_CheckForResend();
    }

    milesGlob.masterVolume.target = 0.0f;
    milesGlob.masterVolume.ratePerMsec = -milesGlob.masterVolume.current;
    MSS_StopSounds(MSS_STOP_ALL_SOUNDS);
}

/* Source: CoDUOMP.exe 0x004105e0..0x00410671.
 * Name and argument: exact same-module Mac symbol ConcatArgs. */
const char *ConcatArgs(int32_t start)
{
    static char line[CL_CONCAT_ARGS_CAPACITY]; /* original 0x008ce4e0 */
    int32_t length = 0;
    const int32_t argumentCount = Cmd_Argc();
    int32_t argument;

    for (argument = start;
         argument < argumentCount;
         ++argument) {
        const char *const text = Cmd_Argv(argument);
        const int32_t textLength = (int32_t)strlen(text);
        if (length + textLength >= CL_CONCAT_ARGS_CAPACITY - 1)
            break;

        memcpy(&line[length], text, (size_t)textLength);
        length += textLength;
        if (argument != argumentCount - 1)
            line[length++] = ' ';
    }

    line[length] = '\0';
    return line;
}

/* Source: CoDUOMP.exe 0x00410680..0x00410715.
 * Name and command registration: exact same-module Mac symbol CL_Vsay_f and
 * the original "vsay" registration at 0x00414eef. */
void CL_Vsay_f(void)
{
    const char *const text = ConcatArgs(1);

    if (clc.voiceChatText[0] != '\0' &&
        strcmp(text, clc.voiceChatText) == 0) {
        ++clc.voiceChatRepeatCount;
        clc.voiceChatTime = cls.realTime;
        return;
    }

    clc.voiceChatRepeatCount = 0;
    strncpy(clc.voiceChatText, text,
            sizeof(clc.voiceChatText) - 1);
    clc.voiceChatText[sizeof(clc.voiceChatText) - 1] = '\0';
    clc.voiceChatTime = cls.realTime;
}

/* Source: CoDUOMP.exe 0x00410720..0x004109a9.
 * Name and source-level token-pair selection: exact same-module Mac symbol
 * CL_PlayVoiceChat. The request text contains alternating voice-command token
 * pairs. Repeated identical vsay requests rotate among those pairs after the
 * original 250-millisecond coalescing delay. */
void CL_PlayVoiceChat(void)
{
    char *cursor;
    const char *token;
    int32_t tokenCount;
    int32_t pair;
    char selectedCommand[CL_VOICE_CHAT_COMMAND_CAPACITY];

    if (clc.voiceChatTime == 0 ||
        clc.voiceChatTime + CL_VOICE_CHAT_DELAY_MSEC >= cls.realTime) {
        return;
    }

    tokenCount = 0;
    cursor = clc.voiceChatText;
    for (;;) {
        token = Com_ParseOnLine(&cursor);
        if (!token || !token[0])
            break;
        tokenCount++;
    }

    if (tokenCount % 2)
        tokenCount--;
    if (tokenCount > 0) {
        clc.voiceChatRepeatCount %= tokenCount / 2;

        cursor = clc.voiceChatText;
        for (pair = 0; pair < clc.voiceChatRepeatCount; pair++) {
            Com_ParseOnLine(&cursor);
            Com_ParseOnLine(&cursor);
        }

        /* Retail builds the selection with unbounded strcpy/strcat into a
         * 16-byte buffer. */
        /* The parsed token in its own local gives retail's strcpy
         * expansion (0x004108c2). */
        token = Com_ParseOnLine(&cursor);
        strcpy(selectedCommand, token);
        strcat(selectedCommand, " ");
        strcat(selectedCommand, Com_ParseOnLine(&cursor));
        /* Retail's literal here is its own zero item in this function's
         * literal run (0x00594960), not the pooled "" (0x0058e74d): a
         * two-byte "\0" literal is the form that emits it there. */
        strcat(selectedCommand, "\0");
        CL_AddReliableCommand(va("voice \"%s\"", selectedCommand));
    }

    clc.voiceChatTime = 0;
    clc.voiceChatRepeatCount = 0;
    clc.voiceChatText[0] = '\0';
}

/* Source: CoDUOMP.exe 0x004109b0..0x004109c0.
 * Name: exact same-module Mac symbol CL_ClearState. The REP STOSD count
 * proves the complete 0x17bb34-byte clientActive_t extent. */
void CL_ClearState(void)
{
    memset(&cl, 0, sizeof(cl));
}

/* Source: CoDUOMP.exe 0x004109d0..0x004109e6.
 * Name: exact same-module Mac symbol CL_ClearStaticDownload. The individual
 * byte stores clear the three strings without erasing their unused tails. */
void CL_ClearStaticDownload(void)
{
    cls.staticDownload.downloadRestart = qfalse;
    cls.staticDownload.downloadTempName[0] = '\0';
    cls.staticDownload.downloadName[0] = '\0';
    cls.staticDownload.originalDownloadName[0] = '\0';
}

/* Source: CoDUOMP.exe 0x004109f0..0x00410b54.
 * Name and show-main-menu argument: exact same-module Mac symbol
 * CL_Disconnect. The two REP STOSD operations are expressed through their
 * complete typed owners, clientActive_t and clientConnection_t. */
void CL_Disconnect(qboolean showMainMenu)
{
    if (com_cl_running == NULL || com_cl_running->integer == 0)
        return;

    (void)Cvar_Set("r_uiFullScreen", "1");

    if (clc.demoRecording != qfalse)
        CL_StopRecord_f();

    if (cls.wwwDownloadDisconnected == 0) {
        if (clc.downloadFile != 0) {
            FS_FCloseFile(clc.downloadFile);
            clc.downloadFile = 0;
        }
        *cls.staticDownload.downloadTempName = *cls.staticDownload.downloadName = 0;
        (void)Cvar_Set("cl_downloadName", "");
    }

    autoupdateStarted = qfalse;
    /* 0x00410a78 clears the standalone update filename at 0x04ad3d00.
     * Preserve cls.serverName so a disconnected WWW download can reconnect
     * to the server that supplied it. */
    autoupdateFilename[0] = '\0';

    if (clc.demoFile != 0) {
        FS_FCloseFile(clc.demoFile);
        clc.demoFile = 0;
    }

    if (uivm != NULL && showMainMenu != qfalse) {
        (void)VM_Call(uivm, UIVM_SET_ACTIVE_MENU, UI_MENU_NONE);
    }

    SCR_StopCinematic();

    if (cls.state >= CA_CONNECTED &&
        clc.reliableSequence - clc.reliableAcknowledge <=
            CODUO_RELIABLE_COMMAND_COUNT) {
        CL_AddReliableCommand("disconnect");
        CL_WritePacket();
        CL_WritePacket();
        CL_WritePacket();
    }

    CL_ClearState();
    memset(&clc, 0, sizeof(clc));
    if (cls.wwwDownloadDisconnected == 0)
        CL_ClearStaticDownload();

    cls.state = CA_DISCONNECTED;
    cl_connectedToPureServer = qfalse;
    fs_checksumFeed = 0;
}

/* Source: CoDUOMP.exe 0x00410b60..0x00410baf.
 * Name and string argument: exact same-module Mac symbol
 * CL_ForwardCommandToServer. */
void CL_ForwardCommandToServer(const char *command)
{
    const char *cmd;

    cmd = Cmd_Argv(0);

    /* ignore key up commands */
    if (cmd[0] == '-')
        return;

    if (clc.demoPlayback || cls.state < CA_CONNECTED || cmd[0] == '+') {
        Com_Printf("Unknown command \"%s\"\n", cmd);
        return;
    }

    if (Cmd_Argc() > 1)
        CL_AddReliableCommand(command);
    else
        CL_AddReliableCommand(cmd);
}

/* Source: CoDUOMP.exe 0x00410bb0..0x00410d9e.
 * Name and behavior: exact same-module Mac symbol CL_RequestAuthorization.
 * The Windows body performs the same CD-key validation, address resolution,
 * sanitization, and authorization request. */
void CL_RequestAuthorization(void)
{
    char sanitizedKey[CL_CDKEY_AUTH_BUFFER_SIZE];
    const cvar_t *anonymous;
    int i, j, l;

    if (CL_CDKeyValidate(
            &cl_cdkey[CL_PRIMARY_CDKEY_OFFSET],
            &cl_cdkeyChecksums[CL_PRIMARY_CDKEY_CHECKSUM_OFFSET]) == qfalse) {
        Com_Error(1, "EXE_ERR_INVALID_CD_KEY");
        return;
    }

    if (cls.cdAuthorizeAddress.port == 0) {
        Com_Printf("Resolving %s\n", "coduoauthorize.activision.com");
        if (NET_StringToAdr("coduoauthorize.activision.com",
                            &cls.cdAuthorizeAddress) == qfalse) {
            Com_Printf("Couldn't resolve address\n");
            return;
        }

        cls.cdAuthorizeAddress.port =
            (uint16_t)BigShort((int16_t)CL_AUTHORIZE_SERVER_PORT);
        Com_Printf("%s resolved to %i.%i.%i.%i:%i\n",
                   "coduoauthorize.activision.com",
                   cls.cdAuthorizeAddress.ip[0],
                   cls.cdAuthorizeAddress.ip[1],
                   cls.cdAuthorizeAddress.ip[2],
                   cls.cdAuthorizeAddress.ip[3],
                   (int32_t)BigShort(
                       (int16_t)cls.cdAuthorizeAddress.port));
    }

    if (cls.cdAuthorizeAddress.type == NA_BAD)
        return;

    if (Cvar_VariableValue("fs_restrict")) {
        Q_strncpyz(sanitizedKey, "demo", sizeof(sanitizedKey));
    } else {
        // only grab the alphanumeric values from the cdkey, to avoid any dashes or spaces
        j = 0;
        l = strlen(cl_cdkey);
        if (l > CL_CDKEY_AUTH_COPY_LIMIT)
            l = CL_CDKEY_AUTH_COPY_LIMIT;
        for (i = 0; i < l; i++) {
            if ((cl_cdkey[i] >= '0' && cl_cdkey[i] <= '9') ||
                (cl_cdkey[i] >= 'a' && cl_cdkey[i] <= 'z') ||
                (cl_cdkey[i] >= 'A' && cl_cdkey[i] <= 'Z')) {
                sanitizedKey[j] = cl_cdkey[i];
                j++;
            }
        }
        sanitizedKey[j] = 0;
    }

    anonymous =
        Cvar_Get("cl_anonymous", "0", CVAR_SYSTEMINFO | CVAR_INIT);
    /* Retail sends the formatted request as the out-of-band format. */
    NET_OutOfBandPrint(NS_CLIENT, cls.cdAuthorizeAddress, va("getKeyAuthorize %i %s", anonymous->integer, sanitizedKey));
}

/* Source: CoDUOMP.exe 0x00410da0..0x00410ddb.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_ForwardToServer_f. */
void CL_ForwardToServer_f(void)
{
    if (cls.state != CA_ACTIVE || clc.demoPlayback != qfalse) {
        Com_Printf("Not connected to a server.\n");
        return;
    }

    if (Cmd_Argc() > CL_FIRST_COMMAND_ARGUMENT) {
        CL_AddReliableCommand(
            Cmd_Args(CL_FIRST_COMMAND_ARGUMENT));
    }
}

/* Source: CoDUOMP.exe 0x00410de0..0x00410f22.
 * Name and no-argument signature: exact same-module Mac symbol CL_Setenv_f.
 * The original command deliberately leaves one trailing space after a
 * multi-word value and uses the MSVC _putenv copying contract. */
void CL_Setenv_f(void)
{
    if (Cmd_Argc() > CL_SETENV_FIRST_VALUE_ARGUMENT) {
        char buffer[CL_SETENV_ASSIGNMENT_CAPACITY];
        int32_t i;

        /* Retail builds the assignment with unbounded strcpy/strcat. */
        strcpy(buffer, Cmd_Argv(CL_SETENV_NAME_ARGUMENT));
        strcat(buffer, "=");

        for (i = CL_SETENV_FIRST_VALUE_ARGUMENT; i < Cmd_Argc(); i++) {
            strcat(buffer, Cmd_Argv(i));
            strcat(buffer, " ");
        }

        putenv(buffer);
    } else if (Cmd_Argc() == CL_SETENV_FIRST_VALUE_ARGUMENT) {
        char *env = getenv(Cmd_Argv(CL_SETENV_NAME_ARGUMENT));

        if (env) {
            Com_Printf("%s=%s\n", Cmd_Argv(CL_SETENV_NAME_ARGUMENT), env);
        } else {
            Com_Printf("%s undefined\n", Cmd_Argv(CL_SETENV_NAME_ARGUMENT), env);
        }
    }
}

/* Source: CoDUOMP.exe 0x00410f30..0x00410f7a.
 * Name and command binding: exact same-module Mac symbol CL_Disconnect_f.
 * SCR_StopCinematic contains the same handle bounds check, cinematic stop,
 * all-sounds stop, and handle reset that MSVC inlined here. */
void CL_Disconnect_f(void)
{
    SCR_StopCinematic();

    if (cls.state != CA_DISCONNECTED &&
        cls.state != CA_CINEMATIC &&
        cls.state != CA_LOGO) {
        Com_Error(ERR_DISCONNECT,
                  "EXE_DISCONNECTED_FROM_SERVER");
    }
}

/* Source: CoDUOMP.exe 0x00410f80..0x00410fdb.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_Reconnect_f. Reconnecting to the local listen-server name is rejected;
 * all other remembered server names are requeued through the command buffer. */
void CL_Reconnect_f(void)
{
    /* Q3 test order: matches the retail literal order of the two messages. */
    if (!strlen(cls.serverName) || !strcmp(cls.serverName, "localhost")) {
        Com_Printf("Can't reconnect to localhost.\n");
        return;
    }
    Cbuf_AddText(va("connect %s\n", cls.serverName));
}

/* Source: CoDUOMP.exe 0x00410fe0..0x004111b8.
 * Name and no-argument signature: exact same-module Mac symbol CL_Connect_f.
 * The client first tears down any local listen server and old connection,
 * resolves the requested address, validates the retail key for non-local
 * servers, then primes the challenge resend state. */
void CL_Connect_f(void)
{
    const char *server;

    if (Cmd_Argc() != CL_CONNECT_ARGUMENT_COUNT) {
        Com_Printf("usage: connect [server]\n");
        return;
    }

    MSS_StopSounds(MSS_STOP_ALL_SOUNDS);
    (void)Cvar_Set("r_uiFullScreen", "0");
    clc.serverMessage[0] = '\0';

    server = Cmd_Argv(CL_CONNECT_SERVER_ARGUMENT);
    if (com_sv_running->integer != 0 &&
        strcmp(server, "localhost") == 0) {
        Com_Shutdown("EXE_SERVERQUIT");
    }

    (void)Cvar_Set("sv_killserver", "1");
    SV_Frame(0);
    CL_Disconnect(qtrue);
    Con_Close();

    strncpy(cls.serverName, server, sizeof(cls.serverName) - 1);
    cls.serverName[sizeof(cls.serverName) - 1] = '\0';

    if (NET_StringToAdr(cls.serverName, &clc.serverAddress) == qfalse) {
        Com_Printf("Bad server address\n");
        cls.state = CA_DISCONNECTED;
        (void)Cvar_Set("ui_dl_running", "0");
        return;
    }

    if (clc.serverAddress.port == 0) {
        clc.serverAddress.port = (uint16_t)BigShort(
            (int16_t)CL_DEFAULT_SERVER_PORT);
    }

    Com_Printf("%s resolved to %i.%i.%i.%i:%i\n",
               cls.serverName,
               clc.serverAddress.ip[0],
               clc.serverAddress.ip[1],
               clc.serverAddress.ip[2],
               clc.serverAddress.ip[3],
               (int32_t)(int16_t)BigShort(
                   (int16_t)clc.serverAddress.port));

    if (!NET_IsLocalAddress(clc.serverAddress) &&
        !CL_CDKeyValidate(&cl_cdkey[CL_PRIMARY_CDKEY_OFFSET], &cl_cdkeyChecksums[CL_PRIMARY_CDKEY_CHECKSUM_OFFSET])) {
        Com_Error(ERR_DROP, "EXE_ERR_INVALID_CD_KEY");
        return;
    }

    // if we aren't playing on a lan, we need to authenticate
    // with the cd key
    if (NET_IsLocalAddress(clc.serverAddress))
        cls.state = CA_CHALLENGING;
    else
        cls.state = CA_CONNECTING;

    cls.keyCatchers = 0;
    clc.connectTime = CL_CONNECT_INITIAL_RESEND_TIME;
    clc.connectPacketCount = 0;
    (void)Cvar_Set(
        "cl_currentServerAddress", server);
}

/* Source: CoDUOMP.exe 0x004111c0..0x00411445.
 * Name and no-argument signature: exact same-module Mac symbol CL_Rcon_f.
 * Arguments containing control/space characters, including an empty
 * argument, are quoted as one remote-console token. The bounded append loops
 * preserve the original all-or-nothing 1024-byte packet limit. */
void CL_Rcon_f(void)
{
    char message[CL_RCON_PACKET_CAPACITY];
    int32_t messageLength;
    netadr_t destination;
    const char *source;
    int32_t argumentIndex;

    /* An empty cvar still permits the password as the first command argument. */
    if (rcon_client_password->string == NULL) {
        Com_Printf(
            "You must set 'rcon_password' before\n"
            "issuing an rcon command.\n");
        return;
    }

    /* Retail stores the four marker bytes separately (0x00411206). */
    message[0] = -1;
    message[1] = -1;
    message[2] = -1;
    message[3] = -1;
    message[CL_RCON_CONNECTIONLESS_MARKER_SIZE] = '\0';
    messageLength = CL_RCON_CONNECTIONLESS_MARKER_SIZE;

    source = "rcon ";
    while (messageLength < CL_RCON_PACKET_CAPACITY &&
           *source != '\0') {
        message[messageLength++] = *source++;
    }

    source = rcon_client_password->string;
    while (messageLength < CL_RCON_PACKET_CAPACITY &&
           *source != '\0') {
        message[messageLength++] = *source++;
    }

    for (argumentIndex = CL_FIRST_COMMAND_ARGUMENT;
         argumentIndex < Cmd_Argc();
         ++argumentIndex) {
        const char *argument;
        qboolean quoteArgument;
        int32_t offset;

        /* Retail tests the length before loading the separator (0x00411266). */
        if (messageLength < CL_RCON_PACKET_CAPACITY) {
            source = " ";
            do {
                if (*source == '\0')
                    break;
                message[messageLength++] = *source++;
            } while (messageLength < CL_RCON_PACKET_CAPACITY);
        }

        argument = Cmd_Argv(argumentIndex);
        quoteArgument = qfalse;
        if (argument[0] == '\0') {
            quoteArgument = qtrue;
        } else {
            for (offset = 0; offset < CL_RCON_PACKET_CAPACITY - messageLength; ++offset) {
                if (argument[offset] == '\0')
                    break;
                if ((int8_t)(uint8_t)argument[offset] <= ' ') {
                    quoteArgument = qtrue;
                    break;
                }
            }
        }

        if (quoteArgument != qfalse &&
            messageLength < CL_RCON_PACKET_CAPACITY) {
            message[messageLength++] = '"';
        }

        if (messageLength < CL_RCON_PACKET_CAPACITY) {
            source = argument;
            do {
                if (*source == '\0')
                    break;
                message[messageLength++] = *source++;
            } while (messageLength < CL_RCON_PACKET_CAPACITY);
        }

        if (quoteArgument != qfalse &&
            messageLength < CL_RCON_PACKET_CAPACITY) {
            message[messageLength++] = '"';
        }
    }

    if (messageLength == CL_RCON_PACKET_CAPACITY) {
        Com_Printf("rcon command too long\n");
        return;
    }
    message[messageLength] = '\0';

    if (cls.state >= CA_CONNECTED) {
        destination = clc.netchan.remoteAddress;
    } else {
        if (strlen(rconAddress->string) == 0) {
            Com_Printf(
                "You must either be connected,\n"
                "or set the 'rconAddress' cvar\n"
                "to issue rcon commands\n");
            return;
        }

        /* Retail ignores a failed address resolution. */
        NET_StringToAdr(rconAddress->string, &destination);
        if (destination.port == 0) {
            destination.port = (uint16_t)BigShort(
                (int16_t)CL_DEFAULT_SERVER_PORT);
        }
    }

    CL_Netchan_SendOOBPacket(
        destination, message, (int32_t)strlen(message) + 1);
}

/* Source: CoDUOMP.exe 0x00411450..0x0041153c.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_SendPureChecksums. The source deliberately builds the command prefix as
 * "Va " and adjusts its first two bytes to "cp" only after appending the
 * checksum text; the trailing space is byte-proven at .rdata 0x005946aa and
 * separates the command name from its first checksum. Preserve that ordering
 * before the inlined CL_AddReliableCommand. */
void CL_SendPureChecksums(void)
{
    const char *pChecksums;
    char cMsg[MAX_STRING_CHARS];
    int i;

    /* if we are pure we need to send back a command with our referenced pk3 checksums */
    pChecksums = FS_ReferencedPakPureChecksums();

    Com_sprintf(cMsg, sizeof(cMsg), "Va ");
    Q_strcat(cMsg, sizeof(cMsg), pChecksums);
    for (i = 0; i < 2; i++) {
        cMsg[i] += CL_PURE_COMMAND_FIRST_CHAR_DELTA + i * 2;
    }
    CL_AddReliableCommand(cMsg);
}

/* Source: CoDUOMP.exe 0x00411540..0x00411553, recovered from an exporter
 * function-boundary gap. The Windows optimizer also inlines this source helper
 * at CL_Vid_Restart_f 0x00411665..0x00411674. The exact same-module Mac symbol
 * CL_ResetPureClientAtServer identifies the boundary; both Windows copies
 * prove the original "vdr" reliable command and va call. */
void CL_ResetPureClientAtServer(void)
{
    CL_AddReliableCommand(va("vdr"));
}

/* Source: CoDUOMP.exe 0x00411560..0x00411793.
 *
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_Vid_Restart_f. MSVC inlines CL_ResetPureClientAtServer,
 * FS_ClearPakReferences, CL_ShutdownRef, and much of Hunk_Clear into this
 * range; the maintained source preserves those original subsystem boundaries.
 */
void CL_Vid_Restart_f(void)
{
    /* Retail 0x0041156e/0x00411570 zeroes the state pointer (EBP) before
     * its size (EBX). */
    uint8_t *savedCgameState = NULL;
    int32_t savedCgameStateSize = 0;

    if (com_sv_running->integer != 0) {
        Com_Printf("Listen server cannot video restart.\n");
        return;
    }

    if (cgvm != NULL) {
        uint8_t *const temporaryState = Hunk_AllocateTempMemoryInternal(0);
        savedCgameStateSize =
            CL_SaveCgameState(
                temporaryState, (int32_t)Hunk_MemoryRemaining());

        savedCgameState = Z_MallocInternal((size_t)savedCgameStateSize);
        memcpy(savedCgameState, temporaryState,
               (size_t)savedCgameStateSize);
        Hunk_FreeTempMemory(temporaryState);
    }

    Cvar_Set("com_expectedhunkusage", "-1");
    /* Retail keeps the room effects (0x00411621 pushes 1). */
    MSS_StopSounds(MSS_STOP_PRESERVE_ROOM_EFFECTS);
    CL_ShutdownCGame();
    CL_ShutdownUI();
    CL_ShutdownRef();
    CL_ResetPureClientAtServer();
    FS_ClearPakReferences(qtrue);
    Hunk_Clear();

    (void)Cvar_Get(
        "cl_language", "0",
        CVAR_ARCHIVE | CVAR_LATCH);
    (void)Cvar_Get(
        "cl_languagetranslate", "1", CVAR_LATCH);
    (void)Cvar_Get(
        "fs_ignoreLozalized", "0", /* retail spelling (0x00594644) */
        CVAR_LATCH | CVAR_CHEAT);

    if (com_sv_running->integer == 0)
        FS_ConditionalRestart(clc.checksumFeed);
    SEH_UpdateLanguageInfo();

    cls.rendererStarted = qfalse;
    cls.uiStarted = qfalse;
    Cvar_Set("cl_paused", "0");
    CL_InitRef();
    CL_StartHunkUsers();

    if (cls.state > CA_CONNECTED &&
        cls.state != CA_CINEMATIC &&
        cls.state != CA_LOGO) {
        CL_InitCGame();
        CL_SendPureChecksums();
    }

    if (savedCgameState != NULL) {
        if (cgvm != NULL) {
            (void)CL_RestoreCgameState(
                savedCgameState, savedCgameStateSize);
        }
        Z_FreeInternal(savedCgameState);
    }
}

/* Source: CoDUOMP.exe 0x004117a0..0x00411846.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_Snd_Restart_f. Sound state is serialized through temporary hunk memory,
 * copied to zone memory across the full sound/video restart, then restored. */
void CL_Snd_Restart_f(void)
{
    uint8_t *temporarySave;
    int32_t saveSize;
    uint8_t *retainedSave;

    if (com_sv_running->integer != 0) {
        Com_Printf("Listen server cannot sound restart.\n");
        return;
    }

    temporarySave =
        Hunk_AllocateTempMemoryInternal(0);
    saveSize =
        MSS_Save(temporarySave, (int32_t)Hunk_MemoryRemaining());

    retainedSave = Z_MallocInternal((size_t)saveSize);
    memcpy(retainedSave, temporarySave, (size_t)saveSize);
    Hunk_FreeTempMemory(temporarySave);

    MSS_Shutdown();
    MSS_Init();
    CL_Vid_Restart_f();

    MSS_Restore(retainedSave, saveSize);
    Z_FreeInternal(retainedSave);
}

/* Source: CoDUOMP.exe 0x00411850..0x00411863.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_OpenedPK3List_f. */
void CL_OpenedPK3List_f(void)
{
    Com_Printf("Opened PK3 Names: %s\n", FS_LoadedPakNames());
}

/* Source: CoDUOMP.exe 0x00411870..0x00411883.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_ReferencedPK3List_f. */
void CL_ReferencedPK3List_f(void)
{
    Com_Printf("Referenced PK3 Names: %s\n",
               FS_ReferencedPakNames());
}

/* Source: CoDUOMP.exe 0x00411890..0x004118da.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_Configstrings_f. */
void CL_Configstrings_f(void)
{
    int32_t index;

    if (cls.state != CA_ACTIVE) {
        Com_Printf("Not connected to a server.\n");
        return;
    }

    for (index = 0;
         index < MAX_CONFIGSTRINGS;
         ++index) {
        const int32_t offset = cl.gameState.stringOffsets[index];
        if (offset != 0) {
            Com_Printf("%4i: %s\n", index,
                       &cl.gameState.stringData[offset]);
        }
    }
}

/* Source: CoDUOMP.exe 0x004118e0..0x00411933.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_Clientinfo_f. */
void CL_Clientinfo_f(void)
{
    Com_Printf("--------- Client Information ---------\n");
    Com_Printf("state: %i\n", cls.state);
    Com_Printf("Server: %s\n", cls.serverName);
    Com_Printf("User info settings:\n");
    Info_Print(Cvar_InfoString(CVAR_USERINFO));
    Com_Printf("--------------------------------------\n");
}
#endif

#if !defined(CLIENT_LIFECYCLE_C_PIECE) || CLIENT_LIFECYCLE_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00411e60..0x004121c8.
 * Name and source-level packet construction: exact same-module Mac symbol
 * CL_CheckForResend. Windows additionally exposes the two optional
 * PbClientConnecting notifications retained behind the modern PB boundary. */
void CL_CheckForResend(void)
{
    int port;
    unsigned int i;
    char data[CL_CONNECT_PACKET_CAPACITY];
    /* The retail frame (0x00411e60) reserves 1028 bytes for the
     * PunkBuster packet copy. */
    char pkt[CL_CONNECT_PACKET_CAPACITY + 4];
    char info[CL_CONNECT_PACKET_CAPACITY];
    int pktlen;

    if (clc.demoPlayback != qfalse)
        return;

    if (cls.state != CA_CONNECTING &&
        cls.state != CA_CHALLENGING) {
        return;
    }

    /* Retail reads cls+0x124 (realTime) at 0x00411e9b. */
    if (cls.realTime - clc.connectTime < CL_CONNECT_RESEND_MSEC)
        return;

    clc.connectTime = cls.realTime;
    clc.connectPacketCount++;

    switch (cls.state) {
    case CA_CONNECTING:
        if (net_lanauthorize->integer != 0 ||
            Sys_IsLANAddress(clc.serverAddress) == qfalse) {
            CL_RequestAuthorization();
        }

        /* Retail 0x004120f8 reuses one PunkBuster packet buffer for both
         * states. */
        strcpy(pkt, "getchallenge");
        pktlen = strlen(pkt);
        PbClientConnecting(PB_CONNECTING_CHALLENGE, pkt, &pktlen);
        NET_OutOfBandPrint(NS_CLIENT, clc.serverAddress, pkt);
        break;

    case CA_CHALLENGING:
        port = Cvar_VariableValue("net_qport");

        Q_strncpyz(info, Cvar_InfoString(CVAR_USERINFO), sizeof(info));
        Info_SetValueForKey(info, "protocol", va("%i", CL_NETWORK_PROTOCOL_VERSION));
        Info_SetValueForKey(info, "qport", va("%i", port));
        Info_SetValueForKey(info, "challenge", va("%i", clc.challenge));

        strcpy(data, "connect ");
        data[8] = '"';

        /* Retail rereads strlen(info) on every iteration (0x00411ff4). */
        for (i = 0; i < strlen(info); i++)
            data[9 + i] = info[i];
        data[9 + i] = '"';
        data[10 + i] = 0;

        pktlen = i + 10;
        memcpy(pkt, data, pktlen);
        PbClientConnecting(PB_CONNECTING_REQUEST, pkt, &pktlen);

        NET_OutOfBandData(NS_CLIENT, clc.serverAddress, (const uint8_t *)data, i + 10);
        cvar_modifiedFlags &= ~CVAR_USERINFO;
        break;

    default:
        Com_Error(ERR_FATAL, "\x15" "CL_CheckForResend: bad cls.state");
    }
}
#endif

#if !defined(CLIENT_LIFECYCLE_C_PIECE) || CLIENT_LIFECYCLE_C_PIECE == 4
/* Source: CoDUOMP.exe 0x00413aa0..0x00413aa9.
 * Name: exact same-module Mac symbol CL_SetRecommended_f. The console command
 * requests the sound restart that startup-time Com_SetRecommended calls omit. */
void CL_SetRecommended_f(void)
{
    Com_SetRecommended(qtrue);
}

/* Source: CoDUOMP.exe 0x00413ab0..0x00413b63.
 * Name and variadic signature: exact same-module Mac symbol CL_RefPrintf.
 * The Windows body formats into its 4096-byte stack buffer before selecting
 * the ordinary, developer, or warning print prefix from printLevel. */
void CL_RefPrintf(int32_t printLevel, const char *format, ...)
{
    char message[CL_REF_PRINT_ORIGINAL_BUFFER_CAPACITY];
    va_list arguments;

    va_start(arguments, format);
    vsprintf(message, format, arguments);
    va_end(arguments);

    if (printLevel == R_PRINT_ALL) {
        Com_Printf("%s", message);
    } else if (printLevel == R_PRINT_WARNING) {
        Com_Printf("^3%s", message); /* yellow */
    } else if (printLevel == R_PRINT_DEVELOPER) {
        Com_DPrintf("^1%s", message); /* red */
    }
}

/* Source: CoDUOMP.exe 0x00413b70..0x00413ba1.
 * Name and signature: exact same-module Mac symbol CL_ShutdownRef. The Windows
 * optimizer also inlines this source helper at CL_Vid_Restart_f
 * 0x00411635..0x00411664 and Sys_Shutdown. The renderer export-table and
 * StatMon clears occur only when a renderer shutdown callback is installed. */
void CL_ShutdownRef(void)
{
    if (re.Shutdown == NULL)
        return;

    re.Shutdown(qtrue);
    memset(&re, 0, sizeof(re));
    StatMon_Reset();
}
#endif

#if !defined(CLIENT_LIFECYCLE_C_PIECE) || CLIENT_LIFECYCLE_C_PIECE == 5
/* Source: CoDUOMP.exe 0x00413c30..0x00413cb3.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_StartHunkUsers. The three started flags independently gate renderer,
 * Miles, and UI initialization, with a Windows event pump after each newly
 * initialized subsystem. */
void CL_StartHunkUsers(void)
{
    if (com_cl_running == NULL || com_cl_running->integer == 0)
        return;

    XModelEnforceExist(
        Cvar_Get("cl_xmodelcheck", "0",
                 CVAR_ARCHIVE | CVAR_LATCH)->integer);

    if (cls.rendererStarted == qfalse) {
        cls.rendererStarted = qtrue;
        CL_InitRenderer();
        Sys_LoadingKeepAlive();
    }

    if (cls.soundStarted == qfalse) {
        cls.soundStarted = qtrue;
        MSS_Init();
        Sys_LoadingKeepAlive();
    }

    if (cls.uiStarted == qfalse) {
        cls.uiStarted = qtrue;
        CL_InitUI();
        Sys_LoadingKeepAlive();
    }
}
#endif

#if !defined(CLIENT_LIFECYCLE_C_PIECE) || CLIENT_LIFECYCLE_C_PIECE == 6
/* Source: CoDUOMP.exe 0x00413f40..0x00413f55.
 * Name and short model-index argument: exact same-module Mac symbol
 * CG_GetGameModel. */
int32_t CG_GetGameModel(int16_t modelIndex)
{
    return VM_Call(cgvm, CGVM_GET_MODEL_HANDLE, modelIndex);
}

/* Source: CoDUOMP.exe 0x00413f60..0x00413f7e.
 * Name and three forwarded arguments: exact same-module Mac symbol
 * CG_DObjCalcPose. */
void CG_DObjCalcPose(void *owner, struct DObj_s *obj,
                     uint32_t *partBits)
{
    (void)VM_Call(cgvm, CGVM_DOBJ_CALC_POSE, (intptr_t)owner, (intptr_t)obj, (intptr_t)partBits);
}

/* Source: CoDUOMP.exe 0x00413f80..0x00413fa4.
 * Name and arguments: exact same-module Mac symbol CL_GetFontInfo. The
 * Windows x87 multiply uses the exact 100.0f constant before truncating the
 * scale to the integer hundredths consumed by UIVM_GET_FONT. */
fontInfo_t *CL_GetFontInfo(int32_t fontHandle, float scale)
{
    const int32_t scaleHundredths = (int32_t)(scale * 100.0f);

    return (fontInfo_t *)VM_Call(uivm, UIVM_GET_FONT, fontHandle, scaleHundredths);
}

/* Source: CoDUOMP.exe 0x00413fb0..0x00414164.
 * Name and renderer API boundary: exact same-module Mac symbol CL_InitRef.
 * Windows constructs all 38 imports, requests API version 14, then copies all
 * 59 returned exports into the client-owned renderer table. */
void CL_InitRef(void)
{
    refimport_t ri;
    refexport_t *ret;

    Com_Printf("----- Initializing Renderer ----\n");

    ri.Cmd_AddCommand = Cmd_AddCommand;
    ri.Cmd_RemoveCommand = Cmd_RemoveCommand;
    ri.Cmd_Argc = Cmd_Argc;
    ri.Cmd_Argv = Cmd_Argv;
    ri.Cmd_ExecuteText = Cbuf_ExecuteText;
    ri.Printf = CL_RefPrintf;
    ri.Error = Com_Error;
    ri.Milliseconds = CL_ScaledMilliseconds;
    ri.Hunk_Alloc = Hunk_AllocInternal;
    ri.Hunk_AllocateTempMemory = Hunk_AllocateTempMemoryInternal;
    ri.Z_Malloc = Z_MallocInternal;
    ri.Z_Free = Z_FreeInternal;
    ri.Hunk_FreeTempMemory = Hunk_FreeTempMemory;
    ri.FS_ReadFile = FS_ReadFile;
    ri.FS_FreeFile = FS_FreeFile;
    ri.FS_WriteFile = FS_WriteFile;
    ri.FS_FreeFileList = FS_FreeFileList;
    ri.FS_ListFiles = FS_ListFiles;
    ri.FS_FileIsInPAK = FS_FileIsInPAK;
    ri.FS_FileExists = FS_FileExists;
    ri.FS_FOpenFileByMode = FS_FOpenFileByMode;
    ri.FS_FCloseFile = FS_FCloseFile;
    ri.FS_Read = FS_Read;
    ri.FS_Write = FS_Write;
    ri.CM_SaveLump = CM_SaveLump;
    ri.CM_PlaneForIndex = CM_PlaneForIndex;
    ri.Cvar_Get = Cvar_Get;
    ri.Cvar_FindVar = Cvar_FindVar;
    ri.Cvar_Set = Cvar_Set;
    ri.Com_SaveCvarsToBuffer = Com_SaveCvarsToBuffer;
    ri.Com_LoadCvarsFromBuffer = Com_LoadCvarsFromBuffer;

    /* cinematic stuff */
    ri.CIN_UploadCinematic = CIN_UploadCinematic;
    ri.CIN_PlayCinematic = CIN_PlayCinematic;
    ri.CIN_RunCinematic = CIN_RunCinematic;

    ri.CG_GetGameModel = CG_GetGameModel;
    ri.CG_DObjCalcPose = CG_DObjCalcPose;
    ri.AdjustFrom640 = SCR_AdjustFrom640;
    ri.CL_GetFontInfo = CL_GetFontInfo;

    ret = GetRefAPI(RENDERER_API_VERSION, &ri);

    Com_Printf("-------------------------------\n");

    if (!ret)
        Com_Error(0, "EXE_ERR_COULDNT_INIT_REFRESH");

    re = *ret;

    (void)Cvar_Set2("cl_paused", "0", qtrue);
}

/* Source: CoDUOMP.exe 0x00414170..0x00414181.
 * Name and command binding: exact same-module Mac symbol
 * CL_startSingleplayer_f. */
void CL_startSingleplayer_f(void)
{
    Sys_StartProcess("CoDUOSP.exe", qtrue);
}

/* Source: CoDUOMP.exe 0x00414190..0x004141a0.
 * Name and value argument: exact same-module Mac symbol set_cl_punkbuster. */
void set_cl_punkbuster(const char *value)
{
    (void)Cvar_Set("cl_punkbuster", value);
}

/* Source: CoDUOMP.exe 0x004141b0..0x004142e4.
 * Name and no-argument signature: exact same-module Mac symbol CL_DrawLogo.
 * The logo is registered as two vertically stacked images. Its split is two
 * thirds of the video height, using the executable's exact 0x3eaaaaab float
 * (nominally one third) after adding the height to itself. */
void CL_DrawLogo(void)
{
    int32_t elapsed;
    float alpha;
    vec4_t color;
    float width;
    float splitY;
    float bottomHeight;

    elapsed = cls.realtime - cls.logoStartTime;
    if (elapsed < cls.logoFadeInDuration) {
        alpha = (float)elapsed / cls.logoFadeInDuration;
    } else if (elapsed > cls.logoTotalDuration - cls.logoFadeOutDuration) {
        alpha = (float)(cls.logoTotalDuration - elapsed) / cls.logoFadeOutDuration;
    } else {
        alpha = 1.0f;
    }

    if (alpha < 0.0f)
        alpha = 0.0f;
    else if (alpha > 1.0f)
        alpha = 1.0f;

    color[0] = alpha;
    color[1] = alpha;
    color[2] = alpha;
    color[3] = 1.0f;
    width = (float)cls.rendererConfig.vidWidth;
    splitY = ((float)cls.rendererConfig.vidHeight + (float)cls.rendererConfig.vidHeight) * 0.33333334f;
    bottomHeight = cls.rendererConfig.vidHeight - splitY;

    re.SetColor(color);
    re.StretchPic(0.0f, 0.0f, width, splitY, 0.0f, 0.0f, 1.0f, 1.0f, cls.logoShaderTop);
    re.StretchPic(0.0f, splitY, width, bottomHeight, 0.0f, 0.0f, 1.0f, 1.0f, cls.logoShaderBottom);
    re.SetColor(NULL);

    /* Mac call set: CL_StopLogo. */
    if (elapsed > cls.logoTotalDuration)
        CL_StopLogo();
}

/* Source: CoDUOMP.exe 0x004142f0..0x004142fa.
 * Name and no-argument signature: exact same-module Mac symbol CL_StopLogo. */
void CL_StopLogo(void)
{
    cls.state = CA_DISCONNECTED;
}

/* Source: CoDUOMP.exe 0x00414300..0x004144f7.
 * Name and command syntax: exact same-module Mac symbol CL_PlayLogo_f. The
 * Windows optimizer inlines SCR_StopCinematic and the one-millisecond
 * MSS_FadeAllSounds reset before entering logo state. */
void CL_PlayLogo_f(void)
{
    enum {
        CL_LOGO_ARGUMENT_COUNT = 5,
        CL_LOGO_SHADER_LOAD_MODE = 2,
        CL_LOGO_START_DELAY_MSEC = 100,
        CL_LOGO_AUDIO_FADE_MSEC = 1
    };
    const char *imageName;

    if (Cmd_Argc() != CL_LOGO_ARGUMENT_COUNT) {
        Com_Printf(
            "USAGE: logo <image name> <fadein seconds> "
            "<full duration seconds> <fadeout seconds>\n");
        return;
    }

    Com_DPrintf("CL_PlayLogo_f\n");

    /* Mac call set: a running logo is stopped through CL_StopLogo before the new one starts; its store is dead
     * under the CA_LOGO store below. */
    if (cls.state == CA_CINEMATIC) {
        SCR_StopCinematic();
    } else if (cls.state == CA_LOGO) {
        CL_StopLogo();
    } else if (cls.state != CA_DISCONNECTED) {
        return;
    }

    cls.state = CA_LOGO;
    if (uivm != NULL) {
        (void)VM_Call(uivm, UIVM_SET_ACTIVE_MENU, UI_MENU_NONE);
    }
    MSS_StopSounds(MSS_STOP_ALL_SOUNDS);
    MSS_FadeAllSounds(1.0f, CL_LOGO_AUDIO_FADE_MSEC);

    imageName = Cmd_Argv(1);
    /* Retail 0x004143f0 multiplies the parsed seconds by a float constant
     * and keeps the full duration in logoTotalDuration until the fades are
     * added. */
    cls.logoFadeInDuration = FastRound((float)coduo_compat_atof(Cmd_Argv(2)) * 1000.0f);
    cls.logoTotalDuration = FastRound((float)coduo_compat_atof(Cmd_Argv(3)) * 1000.0f);
    cls.logoFadeOutDuration = FastRound((float)coduo_compat_atof(Cmd_Argv(4)) * 1000.0f);
    cls.logoTotalDuration += cls.logoFadeInDuration + cls.logoFadeOutDuration;

    cls.logoShaderTop = re.RegisterShaderNoMip(
        va("%s1", imageName), CL_LOGO_SHADER_LOAD_MODE);
    cls.logoShaderBottom = re.RegisterShaderNoMip(
        va("%s2", imageName), CL_LOGO_SHADER_LOAD_MODE);
    cls.logoStartTime = cls.realtime + CL_LOGO_START_DELAY_MSEC;
}

/* Source: CoDUOMP.exe 0x00414500..0x00414f72.
 * Name and no-argument signature: exact same-module Mac symbol CL_Init.
 * The original initializer registers client controls in this order, copies
 * the five autoupdate hostnames into clientStatic_t, installs console
 * commands, initializes renderer/screen state, and executes queued commands. */
void CL_Init(void)
{

    Com_Printf("----- Client Initialization -----\n");
    Con_Init();

    memset(&cl, 0, sizeof(cl));
    cls.state = CA_DISCONNECTED;
    cls.realtime = 0;
    cls.realTime = 0;

    CL_InitInput();

    cl_noprint = Cvar_Get("cl_noprint", "0", 0);
    cl_autocmd = Cvar_Get("cl_autocmd", "1", CVAR_ARCHIVE);
    cl_timeout = Cvar_Get("cl_timeout", "200", 0);
    cl_timeNudge = Cvar_Get("cl_timeNudge", "0", CVAR_TEMP);
    cl_shownet = Cvar_Get("cl_shownet", "0", CVAR_TEMP);
    cl_shownuments = Cvar_Get("cl_shownuments", "0", CVAR_TEMP);
    cl_visibleClients =
        Cvar_Get("cl_visibleClients", "0", CVAR_TEMP);
    cl_showServerCommands =
        Cvar_Get("cl_showServerCommands", "0", 0);
    cl_showSend = Cvar_Get("cl_showSend", "0", CVAR_TEMP);
    cl_showTimeDelta =
        Cvar_Get("cl_showTimeDelta", "0", CVAR_TEMP);
    cl_freezeDemo = Cvar_Get("cl_freezeDemo", "0", CVAR_TEMP);
    rcon_client_password =
        Cvar_Get("rconPassword", "", CVAR_TEMP);
    cl_activeAction = Cvar_Get("activeAction", "", CVAR_TEMP);
    cl_timedemo = Cvar_Get("timedemo", "0", 0);
    cl_avidemo = Cvar_Get("cl_avidemo", "0", 0);
    cl_forceavidemo = Cvar_Get("cl_forceavidemo", "0", 0);
    rconAddress = Cvar_Get("rconAddress", "", 0);

    cl_yawspeed = Cvar_Get("cl_yawspeed", "140", CVAR_ARCHIVE);
    cl_pitchspeed =
        Cvar_Get("cl_pitchspeed", "140", CVAR_ARCHIVE);
    cl_anglespeedkey =
        Cvar_Get("cl_anglespeedkey", "1.5", 0);
    cl_maxpackets =
        Cvar_Get("cl_maxpackets", CL_MAXPACKETS_DEFAULT_TEXT,
                 CVAR_ARCHIVE);
    cl_packetdup = Cvar_Get("cl_packetdup", "1", CVAR_ARCHIVE);
    cl_run = Cvar_Get("cl_run", "1", CVAR_TEMP);
    cl_stance = Cvar_Get("cl_stance", "0", CVAR_TEMP);
    cl_stanceTemp = Cvar_Get("cl_stanceTemp", "0", CVAR_TEMP);
    cl_goStandJumpTime =
        Cvar_Get("cl_goStandJumpTime", "0", CVAR_ARCHIVE);
    cl_sensitivity = Cvar_Get("sensitivity", "5", CVAR_ARCHIVE);
    cl_mouseAccel =
        Cvar_Get("cl_mouseAccel", "0", CVAR_ARCHIVE);
    cl_freelook = Cvar_Get("cl_freelook", "1", CVAR_ARCHIVE);
    cl_showMouseRate = Cvar_Get("cl_showmouserate", "0", 0);
    cl_allowDownload =
        Cvar_Get("cl_allowDownload", "0", CVAR_ARCHIVE);
    cl_svAllowDownload = Cvar_Get(
        "sv_allowDownload", "1",
        CVAR_ARCHIVE | CVAR_SYSTEMINFO);
    cl_wwwDownload = Cvar_Get(
        "cl_wwwDownload", "1",
        CVAR_ARCHIVE | CVAR_USERINFO);
    cl_conXOffset = Cvar_Get("cl_conXOffset", "0", 0);
    cl_inGameVideo =
        Cvar_Get("r_inGameVideo", "1", CVAR_ARCHIVE);
    cl_serverStatusResendTime =
        Cvar_Get("cl_serverStatusResendTime", "750", 0);

    cl_viewPitchCompensate =
        Cvar_Get("cl_viewPitchCompensate", "0", CVAR_ROM);
    cl_viewYawCompensate =
        Cvar_Get("cl_viewYawCompensate", "0", CVAR_ROM);
    cl_bypassMouseInput =
        Cvar_Get("cl_bypassMouseInput", "0", 0);
    m_pitch = Cvar_Get("m_pitch", "0.022", CVAR_ARCHIVE);
    m_yaw = Cvar_Get("m_yaw", "0.022", CVAR_ARCHIVE);
    m_forward = Cvar_Get("m_forward", "0.25", CVAR_ARCHIVE);
    m_side = Cvar_Get("m_side", "0.25", CVAR_ARCHIVE);
    m_filter = Cvar_Get("m_filter", "0", CVAR_ARCHIVE);
    cl_motdString = Cvar_Get("cl_motdString", "", CVAR_ROM);
    cl_ingame = Cvar_Get("cl_ingame", "0", CVAR_ROM);

    (void)Cvar_Get("cl_maxPing", "800", CVAR_ARCHIVE);
    (void)Cvar_Get("cg_drawCompass", "1", CVAR_ARCHIVE);
    (void)Cvar_Get("cg_drawNotifyText", "1", CVAR_ARCHIVE);
    (void)Cvar_Get("cg_descriptiveText", "1", CVAR_ARCHIVE);
    (void)Cvar_Get("cg_drawTeamOverlay", "2", CVAR_ARCHIVE);
    (void)Cvar_Get("cg_drawGun", "1", CVAR_ARCHIVE);
    (void)Cvar_Get("cg_cursorHints", "4", CVAR_ARCHIVE);
    (void)Cvar_Get("cg_voiceSpriteTime", "6000", CVAR_ARCHIVE);
    (void)Cvar_Get("cg_teamChatsOnly", "0", CVAR_ARCHIVE);
    (void)Cvar_Get("cg_noVoiceChats", "0", CVAR_ARCHIVE);
    (void)Cvar_Get("cg_noVoiceText", "0", CVAR_ARCHIVE);
    (void)Cvar_Get("cg_crosshairSize", "48", CVAR_ARCHIVE);
    (void)Cvar_Get("cg_drawCrosshair", "1", CVAR_ARCHIVE);

    (void)Cvar_Get(
        "name", "Unknown Soldier",
        CVAR_ARCHIVE | CVAR_USERINFO);
    (void)Cvar_Get(
        "rate", CL_RATE_DEFAULT_TEXT,
        CVAR_ARCHIVE | CVAR_USERINFO);
    (void)Cvar_Get(
        "snaps", CL_SNAPS_DEFAULT_TEXT,
        CVAR_ARCHIVE | CVAR_USERINFO);
    (void)Cvar_Get(
        "model", "",
        CVAR_ARCHIVE | CVAR_USERINFO);
    (void)Cvar_Get(
        "head", "",
        CVAR_ARCHIVE | CVAR_USERINFO);
    (void)Cvar_Get(
        "handicap", "100",
        CVAR_ARCHIVE | CVAR_USERINFO);
    (void)Cvar_Get(
        "cl_anonymous", "0",
        CVAR_ARCHIVE | CVAR_USERINFO);
    (void)Cvar_Get(
        "cl_guid", "unknown",
        CVAR_ROM | CVAR_USERINFO);
    (void)Cvar_Get(
        "cl_punkbuster", "0",
        CVAR_ROM | CVAR_ARCHIVE | CVAR_USERINFO);
    (void)Cvar_Get("password", "", CVAR_USERINFO);
    (void)Cvar_Get(
        "cg_predictItems", "1",
        CVAR_ARCHIVE | CVAR_USERINFO);
    (void)Cvar_Get("cg_viewsize", "100", CVAR_ARCHIVE);

    cl_waitForFire = Cvar_Get("cl_waitForFire", "0", CVAR_ROM);
    fx_enable = Cvar_Get("fx_enable", "1", CVAR_CHEAT);
    fx_draw = Cvar_Get("fx_draw", "1", CVAR_CHEAT);
    fx_cull = Cvar_Get("fx_cull", "1", 0);
    fx_cullscale = Cvar_Get("fx_cullscale", "1", CVAR_ARCHIVE);
    fx_cullbias = Cvar_Get("fx_cullbias", "0", CVAR_ARCHIVE);
    fx_freeze = Cvar_Get("fx_freeze", "0", CVAR_CHEAT);
    fx_debug = Cvar_Get("fx_debug", "0", CVAR_CHEAT);
    fx_debugBolt = Cvar_Get("fx_debugBolt", "0", CVAR_CHEAT);
    fx_count = Cvar_Get("fx_count", "0", CVAR_CHEAT);

    cl_updateavailable =
        Cvar_Get("cl_updateavailable", "0", CVAR_ROM);
    cl_updatefiles = Cvar_Get("cl_updatefiles", "", CVAR_ROM);
    cl_updateoldversion =
        Cvar_Get("cl_updateoldversion", "", CVAR_ROM);
    cl_updateversion =
        Cvar_Get("cl_updateversion", "", CVAR_ROM);
    cl_serverloadmap =
        Cvar_Get("cl_serverloadmap", "", CVAR_ROM);
    cl_serverloadgametype =
        Cvar_Get("cl_serverloadgametype", "", CVAR_ROM);
    cl_serverloadwaiting =
        Cvar_Get("cl_serverloadwaiting", "0", CVAR_ROM);
    cl_announcerSounds =
        Cvar_Get("cg_announcerSounds", "1", CVAR_ARCHIVE);
    cl_executeString = Cvar_Get("cl_executeString", "", 0);

    strncpy(cls.autoUpdateServerNames[0], "au2cod1.activision.com",
            sizeof(cls.autoUpdateServerNames[0]) - 1);
    cls.autoUpdateServerNames[0]
                             [sizeof(cls.autoUpdateServerNames[0]) - 1] =
        '\0';
    strncpy(cls.autoUpdateServerNames[1], "au2cod2.activision.com",
            sizeof(cls.autoUpdateServerNames[1]) - 1);
    cls.autoUpdateServerNames[1]
                             [sizeof(cls.autoUpdateServerNames[1]) - 1] =
        '\0';
    strncpy(cls.autoUpdateServerNames[2], "au2cod3.activision.com",
            sizeof(cls.autoUpdateServerNames[2]) - 1);
    cls.autoUpdateServerNames[2]
                             [sizeof(cls.autoUpdateServerNames[2]) - 1] =
        '\0';
    strncpy(cls.autoUpdateServerNames[3], "au2cod4.activision.com",
            sizeof(cls.autoUpdateServerNames[3]) - 1);
    cls.autoUpdateServerNames[3]
                             [sizeof(cls.autoUpdateServerNames[3]) - 1] =
        '\0';
    strncpy(cls.autoUpdateServerNames[4], "au2cod5.activision.com",
            sizeof(cls.autoUpdateServerNames[4]) - 1);
    cls.autoUpdateServerNames[4]
                             [sizeof(cls.autoUpdateServerNames[4]) - 1] =
        '\0';

    Cmd_AddCommand("cmd", CL_ForwardToServer_f);
    Cmd_AddCommand("configstrings", CL_Configstrings_f);
    Cmd_AddCommand("clientinfo", CL_Clientinfo_f);
    Cmd_AddCommand("snd_restart", CL_Snd_Restart_f);
    Cmd_AddCommand("vid_restart", CL_Vid_Restart_f);
    Cmd_AddCommand("disconnect", CL_Disconnect_f);
    Cmd_AddCommand("record", CL_Record_f);
    Cmd_AddCommand("demo", CL_PlayDemo_f);
    Cmd_AddCommand("cinematic", CL_PlayCinematic_f);
    Cmd_AddCommand("logo", CL_PlayLogo_f);
    Cmd_AddCommand("stoprecord", CL_StopRecord_f);
    Cmd_AddCommand("connect", CL_Connect_f);
    Cmd_AddCommand("reconnect", CL_Reconnect_f);
    Cmd_AddCommand("localservers", CL_LocalServers_f);
    Cmd_AddCommand("globalservers", CL_GlobalServers_f);
    Cmd_AddCommand("rcon", CL_Rcon_f);
    Cmd_AddCommand("setenv", CL_Setenv_f);
    Cmd_AddCommand("ping", CL_Ping_f);
    Cmd_AddCommand("serverstatus", CL_ServerStatus_f);
    Cmd_AddCommand("showip", CL_ShowIP_f);
    Cmd_AddCommand("fs_openedList", CL_OpenedPK3List_f);
    Cmd_AddCommand("fs_referencedList", CL_ReferencedPK3List_f);
    Cmd_AddCommand("updatehunkusage", CL_UpdateLevelHunkUsage);
    Cmd_AddCommand("startSingleplayer", CL_startSingleplayer_f);
    Cmd_AddCommand("setRecommended", CL_SetRecommended_f);
    Cmd_AddCommand("updatescreen", CL_UpdateScreen_f);
    Cmd_AddCommand("cubemapShot", CL_CubemapShot_f);
    Cmd_AddCommand(
        "localizeSoundAliasFiles", Com_WriteLocalizedSoundAliasFiles);
    Cmd_AddCommand("vsay", CL_Vsay_f);

    autoupdateChecked = qfalse;
    autoupdateStarted = qfalse;
    (void)Cvar_Get("cl_noautoupdate", CL_NOAUTOUPDATE_DEFAULT_TEXT,
                   CVAR_ROM);
    if (!Cvar_VariableValue("cl_noautoupdate"))
        CL_CheckAutoUpdate();

    CL_InitRef();
    SCR_Init();
    Cbuf_Execute();
    (void)Cvar_Set("cl_running", "1");
    Com_Printf("----- Client Initialization Complete -----\n");
}

/* Region 2 of the cl_main unit, after cl_wwwDownloadAbortReported (0x0389fce8): the CL_Shutdown recursion guard
 * (Quake 3's `static qboolean recursive = qfalse`) at 0x0389fcec, then the client counterpart to sv_frameRunning at
 * 0x0389fcf0. Cgame/render entry paths bracket skeleton work with cl_frameRunning so common error cleanup can
 * unwind the cache. */
qboolean cl_shutdownInProgress = qfalse;
qboolean cl_frameRunning = qfalse;

/* Source: CoDUOMP.exe 0x00414f80..0x0041517e.
 * Name and no-argument signature: exact same-module Mac symbol CL_Shutdown.
 * The Windows optimizer inlines CL_ShutdownRef and then clears the complete
 * clientStatic_t object with one REP STOSD. */
void CL_Shutdown(void)
{
    Com_Printf("----- CL_Shutdown -----\n");

    if (cl_shutdownInProgress != qfalse) {
        printf("recursive shutdown\n");
        return;
    }
    cl_shutdownInProgress = qtrue;

    CL_ShutdownDebugData();
    CL_Disconnect(qtrue);
    CL_ShutdownCGame();
    MSS_Shutdown();
    CL_ShutdownRef();
    CL_ShutdownUI();
    CL_ShutdownInput();

    Cmd_RemoveCommand("cmd");
    Cmd_RemoveCommand("configstrings");
    Cmd_RemoveCommand("clientinfo");
    Cmd_RemoveCommand("snd_restart");
    Cmd_RemoveCommand("vid_restart");
    Cmd_RemoveCommand("disconnect");
    Cmd_RemoveCommand("record");
    Cmd_RemoveCommand("demo");
    Cmd_RemoveCommand("cinematic");
    Cmd_RemoveCommand("stoprecord");
    Cmd_RemoveCommand("connect");
    Cmd_RemoveCommand("reconnect");
    Cmd_RemoveCommand("localservers");
    Cmd_RemoveCommand("globalservers");
    Cmd_RemoveCommand("rcon");
    Cmd_RemoveCommand("setenv");
    Cmd_RemoveCommand("ping");
    Cmd_RemoveCommand("serverstatus");
    Cmd_RemoveCommand("showip");
    Cmd_RemoveCommand("fs_openedList");
    Cmd_RemoveCommand("fs_referencedList");
    Cmd_RemoveCommand("updatehunkusage");
    Cmd_RemoveCommand("updatescreen");
    Cmd_RemoveCommand("SaveTranslations");
    Cmd_RemoveCommand("SaveNewTranslations");
    Cmd_RemoveCommand("LoadTranslations");
    Cmd_RemoveCommand("startSingleplayer");
    Cmd_RemoveCommand("buyNow");
    Cmd_RemoveCommand("singlePlayLink");
    Cmd_RemoveCommand("setRecommended");
    Cmd_RemoveCommand("cubemapShot");
    Cmd_RemoveCommand("vsay");

    (void)Cvar_Set("cl_running", "0");
    cl_shutdownInProgress = qfalse;
    memset(&cls, 0, sizeof(cls));

    Com_Printf("-----------------------\n");
}
#endif

#if !defined(CLIENT_LIFECYCLE_C_PIECE) || CLIENT_LIFECYCLE_C_PIECE == 7
qboolean CL_CDKeyValidate(const char *key, const char *checksum)
{
    uint32_t value = 0;
    int32_t keyIndex;
    int32_t bit;
    char calculatedChecksum[CL_CDKEY_CHECKSUM_LENGTH + 1];

    for (keyIndex = 0; keyIndex < CL_CDKEY_CHECKED_LENGTH; keyIndex++) {
        value ^= key[keyIndex];
        for (bit = 8; bit; bit--)
            value = (value & 1) ? (value ^ CL_CDKEY_CHECKSUM_POLYNOMIAL) >> 1 : value >> 1;
    }

    sprintf(calculatedChecksum, "%04x", value);

    if (checksum && !Q_stricmpn(calculatedChecksum, checksum, CL_CDKEY_CHECKSUM_LENGTH))
        return qtrue;
    if (!checksum)
        return qtrue;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00416fc0..0x00416ffa.
 * Name and register-carried arguments: exact same-module Mac symbol
 * CL_SetupForNewServerMap plus the two original packet-reader call sites. */
void CL_SetupForNewServerMap(const char *mapName, const char *gameType)
{
    Com_Printf("Server changing map %s, gametype %s\n",
               mapName, gameType);
    Cvar_Set("cl_serverloadmap", mapName);
    Cvar_Set("cl_serverloadgametype", gameType);
    Cvar_Set("cl_serverloadwaiting", "0");
}
#endif
