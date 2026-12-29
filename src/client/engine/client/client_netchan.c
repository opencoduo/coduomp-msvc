#ifndef CLIENT_NETCHAN_C_DECLS
#define CLIENT_NETCHAN_C_DECLS
#include "cgame.h"

#include <stdint.h>

enum {
    CL_NETCHAN_ENCODE_START = 9,
    CL_NET_PROFILE_DRAW_X = 32,
    CL_NET_PROFILE_DRAW_START_Y = 80,
    CL_NET_PROFILE_DRAW_MODE = 0,
    CL_NET_PROFILE_CHAR_WIDTH = 8,
    CL_NET_PROFILE_CHAR_HEIGHT = 10,
    CL_NET_PROFILE_TEXT_STYLE = 0
};
#endif /* CLIENT_NETCHAN_C_DECLS */

#if !defined(CLIENT_NETCHAN_C_PIECE) || CLIENT_NETCHAN_C_PIECE == 1
/* Source: CoDUOMP.exe 0x004173f0..0x00417450.
 * Name and argument roles: exact same-module Mac symbol
 * CL_Netchan_Encode. */
void CL_Netchan_Encode(uint8_t *data, int32_t length)
{
    const uint8_t *string;
    uint8_t key;
    int32_t index;
    int32_t i;

    string = (const uint8_t *)clc.serverCommands[clc.serverCommandSequence & (CODUO_RELIABLE_COMMAND_COUNT - 1)];
    index = 0;
    key = clc.challenge ^ cl.serverId ^ clc.serverMessageSequence;
    for (i = 0; i < length; i++, data++) {
        if (!string[index])
            index = 0;
        key ^= string[index] << (i & 1);
        index++;
        *data ^= key;
    }
}

/* Source: CoDUOMP.exe 0x00417460..0x004174bd.
 * Name and argument roles: exact same-module Mac symbol
 * CL_Netchan_Decode. */
void CL_Netchan_Decode(uint8_t *data, int32_t length)
{
    const uint8_t *string;
    uint8_t key;
    int32_t index;
    int32_t i;

    string = (const uint8_t *)clc.reliableCommands[clc.reliableAcknowledge & (CODUO_RELIABLE_COMMAND_COUNT - 1)];
    index = 0;
    key = clc.challenge ^ clc.serverMessageSequence;
    for (i = 0; i < length; i++, data++) {
        if (!string[index])
            index = 0;
        key ^= string[index] << (i & 1);
        index++;
        *data ^= key;
    }
}

/* Source: CoDUOMP.exe 0x004174c0..0x004174c7.
 * Evidence: repaired executable-gap record.
 * Name and signature: exact same-module Mac symbol
 * CL_Netchan_TransmitNextFragment. */
void CL_Netchan_TransmitNextFragment(netchan_t *channel)
{
    Netchan_TransmitNextFragment(channel);
}

/* Source: CoDUOMP.exe 0x004174d0..0x004174ec.
 * Evidence: repaired executable-gap record.
 * Name and argument order: exact same-module Mac symbol
 * CL_Netchan_Transmit. */
void CL_Netchan_Transmit(netchan_t *channel, uint8_t *data,
                         int32_t length)
{
    CL_Netchan_Encode(data + CL_NETCHAN_ENCODE_START,
                      length - CL_NETCHAN_ENCODE_START);
    Netchan_Transmit(channel, length, data);
}

/* Source: CoDUOMP.exe 0x004174f0..0x0041751d.
 * Evidence: repaired executable-gap record.
 * Name and signature: exact same-module Mac symbol
 * CL_Netchan_AddOOBProfilePacket. */
void CL_Netchan_AddOOBProfilePacket(int32_t length)
{
    if (net_profile->integer == 0)
        return;

    NetProf_PrepProfiling(&clc.netProfile);
    NetProf_AddPacket(&clc.netProfile->send, length, qfalse);
}
#endif

#if !defined(CLIENT_NETCHAN_C_PIECE) || CLIENT_NETCHAN_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004175a0..0x004175e2.
 * Name: exact same-module Mac symbol CL_Netchan_UpdateProfileStats. */
void CL_Netchan_UpdateProfileStats(void)
{
    if (clc.netchan.profile) {
        NetProf_UpdateStatistics(&clc.netchan.profile->send);
        NetProf_UpdateStatistics(&clc.netchan.profile->receive);
    }
    if (clc.netProfile) {
        NetProf_UpdateStatistics(&clc.netProfile->send);
        NetProf_UpdateStatistics(&clc.netProfile->receive);
    }
}

/* Source: CoDUOMP.exe 0x004175f0..0x0041760f. Exact symbol is absent from the
 * Mac traceback table; its fixed VM draw arguments prove that it is the
 * network-profile line renderer which was inlined throughout the print body. */
static void CL_Netchan_DrawProfileString(int32_t y, const char *text)
{
    CL_DrawString(CL_NET_PROFILE_DRAW_X, y, text,
                  CL_NET_PROFILE_DRAW_MODE, CL_NET_PROFILE_CHAR_WIDTH,
                  CL_NET_PROFILE_CHAR_HEIGHT, CL_NET_PROFILE_TEXT_STYLE);
}

/* Source: CoDUOMP.exe 0x00417610..0x00417b98.
 * Name and printHeader argument: exact same-module Mac symbol
 * CL_Netchan_PrintProfileStats. Windows proves both profile sources, every
 * field offset, the aggregate-bps calculation, all strings, and the console
 * versus cgame-draw routing. */
void CL_Netchan_PrintProfileStats(qboolean printHeader)
{
    char line[MAX_STRING_CHARS];
    int32_t sentBytesPerSecond = 0;
    int32_t receivedBytesPerSecond = 0;
    int32_t y = CL_NET_PROFILE_DRAW_START_Y;
    const netProfileInfo_t *oobProfile;
    const netProfileInfo_t *netchanProfile;

    CL_Netchan_UpdateProfileStats();

    if (printHeader != qfalse)
        Com_Printf("\n\n");

    Com_sprintf(line, sizeof(line), "====================");
    if (printHeader != qfalse) {
        Com_Printf("%s\n", line);
    } else {
        /* Retail 0x004176bb advances from 80 before the first row. */
        y += 10;
        CL_Netchan_DrawProfileString(y, line);
    }

    Com_sprintf(line, sizeof(line), "Client Network Profile:");
    if (printHeader != qfalse) {
        Com_Printf("%s\n\n", line);
    } else {
        y += 10;
        CL_Netchan_DrawProfileString(y, line);
        y += 10;
    }

    Com_sprintf(
        line, sizeof(line),
        "      Source    bps   max   min frag%%");
    if (printHeader != qfalse) {
        Com_Printf("%s\n", line);
    } else {
        y += 10;
        CL_Netchan_DrawProfileString(y, line);
    }

    /* Retail 0x00417788 tests each profile once and prints both of its rows
     * inside the branch. */
    if (clc.netProfile != NULL) {
        oobProfile = clc.netProfile;
        sentBytesPerSecond = oobProfile->send.bytesPerSecond;
        receivedBytesPerSecond = oobProfile->receive.bytesPerSecond;
        Com_sprintf(line, sizeof(line), "    OOB Sent: %5i %5i %5i    -", oobProfile->send.bytesPerSecond,
                    oobProfile->send.maxBytes, oobProfile->send.minBytes);
        if (printHeader != qfalse) {
            Com_Printf("%s\n", line);
        } else {
            y += 10;
            CL_Netchan_DrawProfileString(y, line);
        }
        Com_sprintf(line, sizeof(line), "OOB Recieved: %5i %5i %5i    -", oobProfile->receive.bytesPerSecond,
                    oobProfile->receive.maxBytes, oobProfile->receive.minBytes);
        if (printHeader != qfalse) {
            Com_Printf("%s\n", line);
        } else {
            y += 10;
            CL_Netchan_DrawProfileString(y, line);
        }
    } else {
        Com_sprintf(line, sizeof(line), "    OOB Sent:     0     0     0    -");
        if (printHeader != qfalse) {
            Com_Printf("%s\n", line);
        } else {
            y += 10;
            CL_Netchan_DrawProfileString(y, line);
        }
        Com_sprintf(line, sizeof(line), "OOB Recieved:     0     0     0    -");
        if (printHeader != qfalse) {
            Com_Printf("%s\n", line);
        } else {
            y += 10;
            CL_Netchan_DrawProfileString(y, line);
        }
    }

    if (clc.netchan.profile != NULL) {
        netchanProfile = clc.netchan.profile;
        sentBytesPerSecond += netchanProfile->send.bytesPerSecond;
        receivedBytesPerSecond += netchanProfile->receive.bytesPerSecond;
        Com_sprintf(line, sizeof(line), "        Sent: %5i %5i %5i  %3i%%", netchanProfile->send.bytesPerSecond,
                    netchanProfile->send.maxBytes, netchanProfile->send.minBytes,
                    netchanProfile->send.fragmentPercent);
        if (printHeader != qfalse) {
            Com_Printf("%s\n", line);
        } else {
            y += 10;
            CL_Netchan_DrawProfileString(y, line);
        }
        Com_sprintf(line, sizeof(line), "    Recieved: %5i %5i %5i  %3i%%", netchanProfile->receive.bytesPerSecond,
                    netchanProfile->receive.maxBytes, netchanProfile->receive.minBytes,
                    netchanProfile->receive.fragmentPercent);
        if (printHeader != qfalse) {
            Com_Printf("%s\n", line);
        } else {
            y += 10;
            CL_Netchan_DrawProfileString(y, line);
        }
    } else {
        Com_sprintf(line, sizeof(line), "        Sent:     0     0     0    0%");
        if (printHeader != qfalse) {
            Com_Printf("%s\n", line);
        } else {
            y += 10;
            CL_Netchan_DrawProfileString(y, line);
        }
        Com_sprintf(line, sizeof(line), "    Recieved:     0     0     0    0%");
        if (printHeader != qfalse) {
            Com_Printf("%s\n", line);
        } else {
            y += 10;
            CL_Netchan_DrawProfileString(y, line);
        }
    }

    Com_sprintf(
        line, sizeof(line), "       Total: %5i",
        sentBytesPerSecond + receivedBytesPerSecond);
    if (printHeader != qfalse) {
        Com_Printf("%s\n", line);
    } else {
        y += 10;
        CL_Netchan_DrawProfileString(y, line);
    }
}
#endif
