#include "net_loopback.h"

#include <stdint.h>
#include <string.h>


/*
 * Complete two-endpoint loopback transport.
 *
 * CoDUOMP.exe 0x0044dfa0 and coduo_lnxded 0x08084b49 agree on queue
 * selection, signed counter comparisons, 16-record masking, message copy,
 * cursor publication, and the zeroed NA_LOOPBACK source address.  The send
 * bodies at 0x0044e040 and 0x08084c4c likewise agree on the opposite-endpoint
 * queue, increment-before-copy order, and unchecked signed copy length.
 */
qboolean NET_GetLoopPacket(netsrc_t source, netadr_t *address, msg_t *message)
{
    int32_t i;
    loopback_t *loop;

    loop = &loopbacks[source];
    if (loop->send - loop->get > NET_LOOPBACK_MESSAGE_COUNT)
        loop->get = loop->send - NET_LOOPBACK_MESSAGE_COUNT;

    if (loop->get >= loop->send)
        return qfalse;

    i = loop->get & (NET_LOOPBACK_MESSAGE_COUNT - 1);
    loop->get++;

    /* Retail copies the stored length without validating it (0x0044dff3). */
    memcpy(message->data, loop->msgs[i].data, loop->msgs[i].datalen);
    message->cursize = loop->msgs[i].datalen;
    memset(address, 0, sizeof(*address));
    address->type = NA_LOOPBACK;
    return qtrue;
}

void NET_SendLoopPacket(netsrc_t source, int32_t length, const void *data)
{
    int32_t i;
    loopback_t *loop;

    /* Retail copies the caller's length without validating it (0x0044e06e). */
    loop = &loopbacks[source ^ NET_LOOPBACK_SOCKET_PAIR_MASK];
    i = loop->send & (NET_LOOPBACK_MESSAGE_COUNT - 1);
    loop->send++;

    memcpy(loop->msgs[i].data, data, length);
    loop->msgs[i].datalen = length;
}
