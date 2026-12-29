#ifndef UI_CLIENT_STATE_C_DECLS
#define UI_CLIENT_STATE_C_DECLS
#include "ui_client_state.h"

#include "../client/cgame.h"
#include "../client/server_browser.h"
#include "filesystem/filesystem.h"
#include "client/engine/filesystem/filesystem_cdkey.h"
#include "../platform/pbsdk.h"
#include "ui_module_loader.h"

#include <string.h>
#endif /* UI_CLIENT_STATE_C_DECLS */

#if !defined(UI_CLIENT_STATE_C_PIECE) || UI_CLIENT_STATE_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0041a460..0x0041a4d2.
 * Name, output layout, and field roles: exact same-module Mac symbol
 * GetClientState plus the shared UI syscall ABI. Each string copy deliberately
 * reserves and writes its final NUL byte, matching the three 1023-byte copies
 * in the original. */
void GetClientState(uiClientState_t *state)
{
    state->connectPacketCount = clc.connectPacketCount;
    state->connState = cls.state;

    Q_strncpyz(state->servername, cls.serverName, sizeof(state->servername));
    Q_strncpyz(state->updateInfoString, cls.updateInfoString, sizeof(state->updateInfoString));
    Q_strncpyz(state->messageString, clc.serverMessage, sizeof(state->messageString));

    state->clientNum = cl.snap.ps.psClientNum;
}
#endif

#if !defined(UI_CLIENT_STATE_C_PIECE) || UI_CLIENT_STATE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0041b430..0x0041b43d.
 * Name and boolean role: exact same-module Mac symbol CLUI_SetPbClStatus.
 * The retired PunkBuster implementation is isolated behind the maintained
 * optional-backend boundary. */
void CLUI_SetPbClStatus(qboolean enabled)
{
    if (enabled)
        EnablePbCl();
    else
        DisablePbCl();
}

/* Source: CoDUOMP.exe 0x0041b440..0x0041b452.
 * Windows copies 40 dwords/0xa0 bytes. The exact same-module Mac symbol proves
 * the CL_GetGlconfig name, but that client copies its distinct 0x1490-byte
 * configuration carrier and does not corroborate the Windows field layout.
 * Static as in Quake 3 cl_ui.c; the external CL_GetGlconfig is the cgame
 * unit's (0x004011a0). */
static void CL_GetGlconfig(glconfig_t *config)
{
    memcpy(config, &cls.rendererConfig, sizeof(*config));
}

/* Source: CoDUOMP.exe 0x0041b460..0x0041b48a.
 * Name and signature: exact same-module Mac symbol GetClipboardDataUI. The
 * Windows compiler inlines Q_strncpyz and the Z_FreeInternal tail call. */
void GetClipboardDataUI(char *buffer, int32_t bufferSize)
{
    char *clipboard;

    clipboard = Sys_GetClipboardData();
    if (clipboard == NULL) {
        buffer[0] = '\0';
        return;
    }

    Q_strncpyz(buffer, clipboard, bufferSize);
    Z_FreeInternal(clipboard);
}
#endif

#if !defined(UI_CLIENT_STATE_C_PIECE) || UI_CLIENT_STATE_C_PIECE == 3
/* Source: CoDUOMP.exe 0x0041b520..0x0041b5c9.
 * Name and argument positions: exact same-module Mac symbol CLUI_GetCDKey.
 * The second syscall argument is deliberately unused. If the UI requests a
 * unique key while an fs_game module is active, that module's key/checksum
 * pair is returned; otherwise the primary CoD:UO pair is returned. */
void CLUI_GetCDKey(char *key, int32_t keySize, char *checksum)
{
    cvar_t *fs;

    fs = Cvar_Get("fs_game", "", CVAR_SYSTEMINFO | CVAR_INIT);
    if (UI_usesUniqueCDKey() && fs && fs->string[0] != 0) {
        memcpy(key, &cl_cdkey[CL_UNIQUE_MOD_CDKEY_OFFSET], CL_CDKEY_PART_SIZE);
        key[CL_CDKEY_PART_SIZE] = 0;
        memcpy(checksum, &cl_cdkeyChecksums[CL_UNIQUE_MOD_CDKEY_CHECKSUM_OFFSET], CL_CDKEY_CHECKSUM_SIZE);
        checksum[CL_CDKEY_CHECKSUM_SIZE] = 0;
    } else {
        memcpy(key, cl_cdkey, CL_CDKEY_PART_SIZE);
        key[CL_CDKEY_PART_SIZE] = 0;
        memcpy(checksum, cl_cdkeyChecksums, CL_CDKEY_CHECKSUM_SIZE);
        checksum[CL_CDKEY_CHECKSUM_SIZE] = 0;
    }
}

/* Source: CoDUOMP.exe 0x0041b5d0..0x0041b60f.
 * Exact same-module Mac symbol: CLUI_SetCDKey. The Windows body always updates
 * the primary CoD:UO pair and writes the United Offensive registry record. The
 * same-version Mac body uses the same unique-key predicate as CLUI_GetCDKey.
 * The modern native path retains that selection but maps the primary key to
 * the user-data root, keeping it separate from retail content directories. */
void CLUI_SetCDKey(const char *key, const char *checksum)
{
    memcpy(&cl_cdkey[CL_PRIMARY_CDKEY_OFFSET], key, CL_CDKEY_PART_SIZE);
    cl_cdkey[CL_UNIQUE_MOD_CDKEY_OFFSET] = '\0';
    memcpy(&cl_cdkeyChecksums[CL_PRIMARY_CDKEY_CHECKSUM_OFFSET],
           checksum, CL_CDKEY_CHECKSUM_SIZE);
    cl_cdkeyChecksums[CL_UNIQUE_MOD_CDKEY_CHECKSUM_OFFSET] = '\0';
    Com_WriteCDKey();
}

/* Source: CoDUOMP.exe 0x0041b610..0x0041b64d.
 * Name and argument roles: exact same-module Mac symbol GetConfigString. */
qboolean GetConfigString(int32_t index, char *buffer, int32_t bufferSize)
{
    int32_t offset;

    if (index < 0 || index >= MAX_CONFIGSTRINGS)
        return qfalse;

    offset = cl.gameState.stringOffsets[index];
    if (!offset) {
        if (bufferSize)
            buffer[0] = 0;
        return qfalse;
    }

    Q_strncpyz(buffer, &cl.gameState.stringData[offset], bufferSize);
    return qtrue;
}

/* Source: CoDUOMP.exe 0x0041b650..0x0041b6a7.
 * Name and argument roles: exact same-module Mac symbol GetClientname. */
qboolean GetClientname(int32_t clientNum, char *buffer, int32_t bufferSize)
{
    int32_t index;

    buffer[0] = 0;
    if (!cl.snap.valid)
        return qfalse;

    for (index = 0; index < cl.snap.numClients; ++index) {
        const clientState_t *const client =
            &cl.parseClients[
                (cl.snap.firstClientSequence + index) &
                (CODUO_PARSE_RING_COUNT - 1)];
        if (client->clientNum == clientNum) {
            /* Retail 0x0041b699: plain strncpy, no terminator. */
            strncpy(buffer, client->name, bufferSize);
            return qtrue;
        }
    }

    return qfalse;
}
#endif
