#include "server_authorize.h"

#include "qcommon/com_parse.h"
#include "reference_client_crt.h"
#include "filesystem/filesystem.h"
#include "qcommon/net_compare.h"
#include "qcommon/net_text.h"
#include "qcommon/netchan.h"
#include "qcommon/q_command.h"
#include "qcommon/q_cvar.h"
#include "qcommon/q_endian.h"
#include "qcommon/q_string.h"
#include "server_client_message.h"
#include "server_commands.h"
#include "server_master.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SV_BAN_STRNICMP strnicmp

enum {
    SERVER_AUTHORIZE_MILLISECONDS_PER_SECOND = 1000,
    SERVER_AUTHORIZE_TIMEOUT_MSEC = 5000,
    SERVER_AUTHORIZE_PORT = 20600
};

extern serverStatic_t svs;
extern cvar_t *sv_kickBanTime;
extern cvar_t *sv_onlyVisibleClients;

void Com_Printf(const char *format, ...);
void Com_DPrintf(const char *format, ...);
qboolean Sys_IsLANAddress(netadr_t address);
#define AUTHORIZE_SERVER_NAME "coduoauthorize.activision.com"

#ifndef CODUO_DISABLE_SERVER_AUTH
#define CODUO_DISABLE_SERVER_AUTH 0
#endif

/*
 * Complete authorization handshake, GUID cache, and persistent ban-file
 * subsystem shared by the Windows client engine and Linux dedicated engine.
 * The supporting Mac client exports the same canonical function names.
 *
 * Function                              Windows       Linux
 * SV_GetChallenge                       0x00458c50    0x080897d4
 * SV_AuthorizeRequest                    0x00459020    0x08089c3f
 * SV_AuthorizeIpPacket                   0x00459590    0x0808a1f0
 * SV_AuthorizeGuidRecentlySeen          0x00459160    0x08089d79
 * SV_AuthorizeGuidOnBanList             0x004591d0    0x08089dfc
 * SV_AuthorizeGuidCacheSelectSlot       0x004592a0    0x08089e9a
 * SV_AuthorizeGuidCacheStore            0x004592e0    0x08089ef9
 * SV_BanClient                          0x00459300    0x08089f25
 * SV_UnbanClient                        0x004593d0    0x0808a021
 *
 * Linux calls Com_Parse where Windows inlines its unget-token prelude before
 * calling Com_ParseExt(..., qtrue); the common source uses that canonical
 * wrapper.  Linux calls Q_strncpyz where Windows emits its exact strncpy-then-
 * terminate body inline.  The ban-name comparison retains only the CRT name
 * selected by each original platform: _strnicmp on Windows and strncasecmp on
 * Linux/Mac. SV_GetChallenge uses the selected server random numeric domain.
 */

void SV_GetChallenge(netadr_t from)
{
    int32_t i;
    int32_t oldest;
    int32_t oldestTime;
    challenge_t *challenge;

    oldest = 0;
    oldestTime = INT32_MAX;

    /* see if we already have a challenge for this ip */
    challenge = &svs.challenges[0];
    for (i = 0; i < MAX_CHALLENGES; i++, challenge++) {
        if (!challenge->connected && NET_CompareAdr(from, challenge->address)) {
            break;
        }
        if (challenge->slotTimestamp < oldestTime) {
            oldestTime = challenge->slotTimestamp;
            oldest = i;
        }
    }

    if (i == MAX_CHALLENGES) {
        /* this is the first time this client has asked for a challenge */
        challenge = &svs.challenges[oldest];
        challenge->challengeNumber = ((rand() << 16) ^ rand()) ^ svs.time;
        challenge->address = from;
        challenge->authorizeStartTime = svs.realTime;
        challenge->firstPingMsec = 0;
        challenge->slotTimestamp = svs.realTime;
        challenge->connected = qfalse;
        i = oldest;
    }

#if CODUO_DISABLE_SERVER_AUTH
    challenge->pingStartTime = svs.realTime;
    if (sv_onlyVisibleClients->integer != 0) {
        NET_OutOfBandPrint(NS_SERVER, from, "challengeResponse %i %i",
                           challenge->challengeNumber,
                           sv_onlyVisibleClients->integer);
    } else {
        NET_OutOfBandPrint(NS_SERVER, from, "challengeResponse %i",
                           challenge->challengeNumber);
    }
    return;
#endif

    if (net_lanauthorize->integer == 0 &&
        Sys_IsLANAddress(from) != qfalse) {
        challenge->pingStartTime = svs.realTime;
        if (sv_onlyVisibleClients->integer != 0) {
            NET_OutOfBandPrint(NS_SERVER, from, "challengeResponse %i %i",
                               challenge->challengeNumber,
                               sv_onlyVisibleClients->integer);
        } else {
            NET_OutOfBandPrint(NS_SERVER, from, "challengeResponse %i",
                               challenge->challengeNumber);
        }
        return;
    }

    if (svs.authorizeServerAddress.ip[0] == 0 &&
        svs.authorizeServerAddress.type != NA_BAD) {
        Com_Printf("Resolving %s\n", AUTHORIZE_SERVER_NAME);
        if (NET_StringToAdr(AUTHORIZE_SERVER_NAME,
                            &svs.authorizeServerAddress) == qfalse) {
            Com_Printf("Couldn't resolve address\n");
            return;
        }
        svs.authorizeServerAddress.port = BigShort(SERVER_AUTHORIZE_PORT);
        Com_Printf("%s resolved to %i.%i.%i.%i:%i\n",
                   AUTHORIZE_SERVER_NAME,
                   svs.authorizeServerAddress.ip[0],
                   svs.authorizeServerAddress.ip[1],
                   svs.authorizeServerAddress.ip[2],
                   svs.authorizeServerAddress.ip[3],
                   BigShort(svs.authorizeServerAddress.port));
    }

    if (svs.realTime - challenge->authorizeStartTime >
        SERVER_AUTHORIZE_TIMEOUT_MSEC) {
        if (NET_CompareAdr(from, *SV_MasterAddress()) == qfalse) {
            /* Linux 0x08089b39 calls Com_DPrintf at 0x08070297; the former
             * recovered Com_Printf spelling was a transcription error. */
            Com_DPrintf("authorize server timed out\n");
            challenge->pingStartTime = svs.realTime;
            if (sv_onlyVisibleClients->integer != 0) {
                NET_OutOfBandPrint(NS_SERVER, challenge->address,
                                   "challengeResponse %i %i",
                                   challenge->challengeNumber,
                                   sv_onlyVisibleClients->integer);
            } else {
                NET_OutOfBandPrint(NS_SERVER, challenge->address,
                                   "challengeResponse %i",
                                   challenge->challengeNumber);
            }
            return;
        }
    }

    SV_AuthorizeRequest(from, svs.challenges[i].challengeNumber);
}

void SV_AuthorizeRequest(netadr_t from, int32_t challenge)
{
cvar_t *fsGameCvar;
cvar_t *allowAnonymous;

#if CODUO_DISABLE_SERVER_AUTH
    (void)from;
    (void)challenge;
#else
    char fsGame[MAX_STRING_CHARS];

    if (svs.authorizeServerAddress.type == NA_BAD) {
        return;
    }

    fsGame[0] = '\0';
    fsGameCvar = Cvar_Get("fs_game", "", CVAR_SYSTEMINFO | CVAR_INIT);
    if (fsGameCvar != NULL && fsGameCvar->string[0] != '\0') {
        /* Retail 0x00459070 copies without a bound (stack overflow for an
         * fs_game of 1024+ characters). */
        strcpy(fsGame, fsGameCvar->string);
    }

    Com_DPrintf("sending getIpAuthorize for %s\n", NET_AdrToString(from));
    allowAnonymous = Cvar_Get("sv_allowAnonymous", "0", CVAR_SERVERINFO);
    NET_OutOfBandPrint(NS_SERVER, svs.authorizeServerAddress,
                       "getIpAuthorize %i %i.%i.%i.%i %s %i",
                       challenge,
                       from.ip[0], from.ip[1], from.ip[2], from.ip[3],
                       fsGame, allowAnonymous->integer);
#endif
}

qboolean SV_AuthorizeGuidRecentlySeen(int32_t guid)
{
    unsigned int slot;

    if (!guid) {
        return qfalse;
    }

    /* Equality and unordered results count as recently seen (0x004591aa). */
    for (slot = 0; slot < SERVER_AUTHORIZE_GUID_CACHE_ENTRY_COUNT; slot++) {
        if (svs.authorizeGuidCache[slot].numericGuid == guid &&
            !(svs.time - svs.authorizeGuidCache[slot].cacheTime > sv_kickBanTime->value * SERVER_AUTHORIZE_MILLISECONDS_PER_SECOND)) {
            return qtrue;
        }
    }
    return qfalse;
}

qboolean SV_AuthorizeGuidOnBanList(int32_t guid)
{
    void *fileBuffer;
    char *scan;
    qboolean found;

    if (!guid) {
        return qfalse;
    }
    if (FS_ReadFile("ban.txt", &fileBuffer) < 0) {
        return qfalse;
    }

    scan = fileBuffer;
    found = qfalse;
    for (;;) {
        char *const token = Com_Parse(&scan);
        if (token[0] == '\0') {
            break;
        }
        if (atoi(token) == guid) {
            found = qtrue;
            break;
        }
        Com_SkipRestOfLine(&scan);
    }

    FS_FreeFile(fileBuffer);
    return found;
}

int32_t SV_AuthorizeGuidCacheSelectSlot(void)
{
    int32_t oldestSlot = 0;
    unsigned int slot;

    for (slot = 0;
         slot < SERVER_AUTHORIZE_GUID_CACHE_ENTRY_COUNT;
         ++slot) {
        if (svs.authorizeGuidCache[slot].numericGuid == 0) {
            return slot;
        }
        if (svs.authorizeGuidCache[slot].cacheTime <
            svs.authorizeGuidCache[oldestSlot].cacheTime) {
            oldestSlot = slot;
        }
    }
    return oldestSlot;
}

void SV_AuthorizeGuidCacheStore(int32_t guid)
{
    const int32_t slot = SV_AuthorizeGuidCacheSelectSlot();
    svs.authorizeGuidCache[slot].numericGuid = guid;
    svs.authorizeGuidCache[slot].cacheTime = svs.time;
}

void SV_BanClient(client_t *client)
{
    int32_t fileHandle;
    char cleanName[SERVER_PLAYER_NAME_BUFFER_SIZE];

    if (client->netchan.remoteAddress.type == NA_LOOPBACK) {
        SV_SendServerCommand(NULL, qfalse,
                             "e \"EXE_CANNOTKICKHOSTPLAYER\"");
        return;
    }

    if (client->guid == 0 ||
        SV_AuthorizeGuidOnBanList(client->guid) != qfalse) {
        return;
    }

    if (FS_FOpenFileByMode("ban.txt", &fileHandle, FS_APPEND) < 0) {
        return;
    }

    Q_strncpyz(cleanName, client->name, SERVER_PLAYER_NAME_BUFFER_SIZE);
    /* coduo_lnxded 0x08089fc7 discards the cleaner's result and prints the
     * buffer; retail then loads the GUID before the handle (0x00459382). */
    Q_CleanStr(cleanName);
    FS_Printf(fileHandle, "%i %s\r\n", client->guid, cleanName);
    FS_FCloseFile(fileHandle);

    SV_DropClient(client, "EXE_PLAYERKICKED");
    client->lastPacketTime = svs.realTime;
}

void SV_UnbanClient(const char *name)
{
    void *fileBuffer;
    int32_t fileLength = FS_ReadFile("ban.txt", &fileBuffer);
    char cleanName[SERVER_PLAYER_NAME_BUFFER_SIZE];
    size_t cleanNameLength;
    char *fileText;
    char *scan;
    int32_t removedCount;
    if (fileLength < 0) {
        return;
    }

    Q_strncpyz(cleanName, name, SERVER_PLAYER_NAME_BUFFER_SIZE);
    cleanNameLength = strlen(Q_CleanStr(cleanName));

    fileText = fileBuffer;
    scan = fileText;
    removedCount = 0;
    for (;;) {
        char *const lineStart = scan;
        char *const token = Com_Parse(&scan);
        qboolean removeLine;
        if (token[0] == '\0') {
            break;
        }

        while (*scan && *scan <= ' ') {
            ++scan;
        }

        removeLine = SV_BAN_STRNICMP(scan, cleanName, cleanNameLength) == 0 &&
            (scan[cleanNameLength] == '\r' ||
             scan[cleanNameLength] == '\n');

        Com_SkipRestOfLine(&scan);
        if (removeLine != qfalse) {
            ++removedCount;
            memmove(lineStart, scan,
                    (size_t)(fileLength -
                             (int32_t)(scan - fileText)) + 1);
            fileLength -= (int32_t)(scan - lineStart);
            scan = lineStart;
        }
    }

    FS_WriteFile("ban.txt", fileText, fileLength);
    FS_FreeFile(fileBuffer);

    if (removedCount) {
        Com_Printf("unbanned %i user(s) named %s\n", removedCount, cleanName);
    } else {
        Com_Printf("no banned user has name %s\n", cleanName);
    }
}

void SV_AuthorizeIpPacket(netadr_t from)
{
    int32_t challenge;
    int32_t i;
    const char *s;
    const char *r;
    char ret[MAX_STRING_CHARS];

    /* Windows calls NET_CompareBaseAdrSigned directly; Linux calls its
     * boolean NET_CompareBaseAdr wrapper at 0x080848cb. Both intentionally
     * ignore the packet's source port. */
    if (NET_CompareBaseAdr(from, svs.authorizeServerAddress) == qfalse) {
        Com_Printf("SV_AuthorizeIpPacket: not from authorize server\n");
        return;
    }

    challenge = atoi(Cmd_Argv(1));

    /* coduo_lnxded 0x0808a24f..0x0808abaa indexes svs.challenges[i] at every
     * use; retail keeps the scaled index in ESI (0x004596a6). */
    for (i = 0; i < MAX_CHALLENGES; i++) {
        if (svs.challenges[i].challengeNumber == challenge) {
            break;
        }
    }
    if (i == MAX_CHALLENGES) {
        Com_Printf("SV_AuthorizeIpPacket: challenge not found\n");
        return;
    }

    svs.challenges[i].pingStartTime = svs.realTime;
    s = Cmd_Argv(2);
    r = Cmd_Argv(3);
    Q_strncpyz(svs.challenges[i].authGuidString, Cmd_Argv(5),
               sizeof(svs.challenges[i].authGuidString));

    if (!Q_stricmp(s, "demo")) {
        if (Cvar_VariableValue("fs_restrict") != 0.0f) {
            NET_OutOfBandPrint(NS_SERVER, svs.challenges[i].address,
                               "challengeResponse %i",
                               svs.challenges[i].challengeNumber);
            return;
        }
        NET_OutOfBandPrint(NS_SERVER, svs.challenges[i].address,
                           "error\nEXE_ERR_NOT_A_DEMO_SERVER");
        memset(&svs.challenges[i], 0, sizeof(svs.challenges[i]));
        return;
    }

    if (!Q_stricmp(s, "accept")) {
        svs.challenges[i].numericGuid = atoi(Cmd_Argv(4));
        if (SV_AuthorizeGuidOnBanList(svs.challenges[i].numericGuid)) {
            Com_Printf("rejected connection from permanently banned GUID %i\n",
                       svs.challenges[i].numericGuid);
            NET_OutOfBandPrint(NS_SERVER, svs.challenges[i].address,
                               "error\n\x15" "You are permanently banned from this server");
            memset(&svs.challenges[i], 0, sizeof(svs.challenges[i]));
            return;
        }
        if (SV_AuthorizeGuidRecentlySeen(svs.challenges[i].numericGuid)) {
            Com_Printf("rejected connection from temporarily banned GUID %i\n",
                       svs.challenges[i].numericGuid);
            NET_OutOfBandPrint(NS_SERVER, svs.challenges[i].address,
                               "error\n\x15" "You are temporarily banned from this server");
            memset(&svs.challenges[i], 0, sizeof(svs.challenges[i]));
            return;
        }
        if (!svs.challenges[i].connected) {
            if (sv_onlyVisibleClients->integer) {
                NET_OutOfBandPrint(NS_SERVER, svs.challenges[i].address,
                                   "challengeResponse %i %i",
                                   svs.challenges[i].challengeNumber,
                                   sv_onlyVisibleClients->integer);
            } else {
                NET_OutOfBandPrint(NS_SERVER, svs.challenges[i].address,
                                   "challengeResponse %i",
                                   svs.challenges[i].challengeNumber);
            }
        }
        return;
    }

    if (!Q_stricmp(s, "deny")) {
        if (!r || !r[0]) {
            NET_OutOfBandPrint(NS_SERVER, svs.challenges[i].address,
                               "error\nEXE_ERR_CDKEY_IN_USE");
        } else if (!Q_stricmp(r, "CLIENT_UNKNOWN_TO_AUTH")) {
            NET_OutOfBandPrint(NS_SERVER, svs.challenges[i].address, "needcdkey");
        } else if (!Q_stricmp(r, "BAD_CDKEY")) {
            NET_OutOfBandPrint(NS_SERVER, svs.challenges[i].address, "needcdkey");
        } else if (!Q_stricmp(r, "INVALID_CDKEY")) {
            NET_OutOfBandPrint(NS_SERVER, svs.challenges[i].address,
                               "error\nEXE_ERR_CDKEY_IN_USE");
        } else if (!Q_stricmp(r, "BANNED_CDKEY")) {
            NET_OutOfBandPrint(NS_SERVER, svs.challenges[i].address,
                               "error\nEXE_ERR_BAD_CDKEY");
        } else {
            NET_OutOfBandPrint(NS_SERVER, svs.challenges[i].address,
                               "error\nEXE_ERR_BAD_CDKEY");
        }
        memset(&svs.challenges[i], 0, sizeof(svs.challenges[i]));
        return;
    }

    if (!r || !r[0]) {
        NET_OutOfBandPrint(NS_SERVER, svs.challenges[i].address,
                           "error\nEXE_ERR_BAD_CDKEY");
    } else {
        /* Retail 0x004599cb formats into a 1024-byte buffer with an unbounded
         * sprintf and then passes that buffer as the packet format string. */
        sprintf(ret, "error\n%s", r);
        NET_OutOfBandPrint(NS_SERVER, svs.challenges[i].address, ret);
    }
    memset(&svs.challenges[i], 0, sizeof(svs.challenges[i]));
}

#undef SV_BAN_STRNICMP
