#include "net_text.h"

#include "huffman.h"
#include "netchan.h"
#include "client/engine/client/cgame.h"
#include "client/engine/server/server.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum {
    NET_OOB_MARKER_BYTES = sizeof(int32_t),
    NET_OOB_COMPRESS_SKIP_BYTES = 12,
    NET_OOB_PRINT_BUFFER_SIZE = 32768,
    NET_OOB_DATA_BUFFER_SIZE = 65536,
    NET_OOB_DATA_PAYLOAD_CAPACITY =
        NET_OOB_DATA_BUFFER_SIZE - NET_OOB_MARKER_BYTES
};

/*
 * Complete connectionless packet-construction cluster shared by CoDUOMP and
 * the Linux dedicated engine. The supporting Mac client exports the same
 * canonical names. Packet geometry, unbounded formatting/copies, compression,
 * transport arguments, and post-send profile ordering agree.
 *
 * Function                    Windows       Linux
 * NET_OutOfBandPrint          0x0044e140    0x08084d76
 * NET_OutOfBandData           0x0044e240    0x08084e2c
 * NET_OutOfBandPbPacket       0x0044e340    0x08084f14
 *
 * Only profile ownership differs: CoDUOMP selects its client or server
 * profile, while the dedicated engine has only the server profile. CoDUOMP
 * tests the source before net_profile in each constructor (0x0044e1a5,
 * 0x0044e2a6), and every constructor carries a stack cookie (units.mk).
 */

void Com_Printf(const char *format, ...);

void NET_OutOfBandPrint(netsrc_t source, netadr_t address,
                        const char *format, ...)
{
    char string[NET_OOB_PRINT_BUFFER_SIZE];
    va_list arguments;
    int32_t packetLength;

    /* set the header */
    string[0] = -1;
    string[1] = -1;
    string[2] = -1;
    string[3] = -1;

    va_start(arguments, format);
    vsprintf(string + NET_OOB_MARKER_BYTES, format, arguments);
    va_end(arguments);

    /* send the datagram */
    packetLength = strlen(string);
    NET_SendPacket(source, packetLength, string, address);
    /* Mac call set: the two profile helpers, inlined by Windows LTCG. */
    if (source == NS_SERVER)
        SV_Netchan_AddOOBProfilePacket(packetLength);
    else
        CL_Netchan_AddOOBProfilePacket(packetLength);
}

void NET_OutOfBandData(netsrc_t source, netadr_t address,
                       const uint8_t *data, int32_t length)
{
    uint8_t packet[NET_OOB_DATA_BUFFER_SIZE];
    msg_t message;

    packet[0] = UINT8_MAX;
    packet[1] = UINT8_MAX;
    packet[2] = UINT8_MAX;
    packet[3] = UINT8_MAX;
    if (length > 0) {
        memcpy(packet + NET_OOB_MARKER_BYTES, data, (size_t)length);
    }

    message.data = packet;
    message.cursize = length + NET_OOB_MARKER_BYTES;
    Huff_Compress(&message, NET_OOB_COMPRESS_SKIP_BYTES);
    NET_SendPacket(source, message.cursize, message.data, address);
    /* Mac call set: the two profile helpers, inlined by Windows LTCG. */
    if (source == NS_SERVER)
        SV_Netchan_AddOOBProfilePacket(message.cursize);
    else
        CL_Netchan_AddOOBProfilePacket(message.cursize);
}

void NET_OutOfBandPbPacket(netsrc_t source, netadr_t address,
                           const void *data, int32_t length)
{
    uint8_t packet[NET_OOB_DATA_BUFFER_SIZE];
    int32_t packetLength;

    packet[0] = UINT8_MAX;
    packet[1] = UINT8_MAX;
    packet[2] = UINT8_MAX;
    packet[3] = UINT8_MAX;
    memcpy(packet + NET_OOB_MARKER_BYTES, data, length);

    packetLength = length + NET_OOB_MARKER_BYTES;
    NET_SendPacket(source, packetLength, packet, address);
    /* Mac call set: the two profile helpers, inlined by Windows LTCG. */
    if (source == NS_SERVER)
        SV_Netchan_AddOOBProfilePacket(packetLength);
    else
        CL_Netchan_AddOOBProfilePacket(packetLength);
}
