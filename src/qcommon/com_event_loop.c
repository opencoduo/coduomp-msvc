/* Built with /GS: retail Com_EventLoop 0x0043abc0 loads the security cookie. */
#include "com_event_loop.h"

#include "com_event_loop_services.h"

#include "com_event_queue.h"
#include "net_loopback.h"
#include "q_command.h"
#include "qcommon_limits.h"
#include "qcommon_runtime_types.h"
#include "server/engine/server_packet.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

extern cvar_t *com_speeds;
extern cvar_t *com_sv_running;

void Com_Error(errorParm_t code, const char *format, ...);
void Com_Printf(const char *format, ...);

/*
 * The original Windows client and Linux dedicated engine implement the same
 * packet timing operation:
 *
 *   CoDUOMP.exe   0x0043ab00
 *   coduo_lnxded  0x08070eee
 *
 * Both sample the wrapping millisecond clock only while com_speeds is enabled,
 * execute SV_PacketEvent, then print the elapsed dword only for mode 3.
 */
void Com_RunAndTimeServerPacket(const netadr_t *from, msg_t *message)
{
    int t1, t2, msec;

    t1 = 0;
    if (com_speeds->integer) {
        t1 = COM_EVENT_MILLISECONDS();
    }

    SV_PacketEvent(*from, message);

    if (com_speeds->integer) {
        /* Retail reloads com_speeds before the subtraction (0x0043ab98). */
        t2 = COM_EVENT_MILLISECONDS();
        msec = t2 - t1;
        if (com_speeds->integer == 3) {
            Com_Printf("SV_PacketEvent time: %i\n", msec);
        }
    }
}

/*
 * Complete event dispatcher:
 *
 *   CoDUOMP.exe   0x0043abc0..0x0043ae81
 *   coduo_lnxded  0x08070f7c..0x0807123d
 *
 * The event cases, packet bounds test, server/client selection, loopback
 * drains, and returned timestamp agree. The target service macros preserve
 * only two build edges from the retained bodies: the dedicated null-client
 * mouse/joystick hooks receive the event time, and event payloads are released
 * through the allocator that created them on that target. They expand at the
 * call site and introduce no runtime adapter.
 */
int32_t Com_EventLoop(void)
{
    sysEvent_t event;
    netadr_t from;
    uint8_t messageBuffer[MAX_MSGLEN];
    msg_t message;

    memset(messageBuffer, 0, sizeof(messageBuffer));
    MSG_Init(&message, messageBuffer, (int32_t)sizeof(messageBuffer));

    for (;;) {
        event = Com_GetEvent();

        /* No more events: drain the loopback channels and return
         * (0x0043adb2). */
        if (event.type == SE_NONE) {
            while (NET_GetLoopPacket(NS_CLIENT, &from, &message))
                COM_EVENT_DISPATCH_CLIENT_PACKET(from, message, event.time);

            while (NET_GetLoopPacket(NS_SERVER, &from, &message)) {
                if (com_sv_running->integer)
                    Com_RunAndTimeServerPacket(&from, &message);
            }

            return event.time;
        }

        switch (event.type) {
        /* default: leads the switch in source, matching the retail literal order. */
        default:
            Com_Error(ERR_FATAL, "\x15" "Com_EventLoop: bad event type %i", event.type);
            break;
        case SE_NONE:
            break;
        case SE_KEY:
            COM_EVENT_DISPATCH_KEY(event);
            break;
        case SE_CHAR:
            COM_EVENT_DISPATCH_CHAR(event);
            break;
        case SE_MOUSE:
            COM_EVENT_DISPATCH_MOUSE(event);
            break;
        case SE_JOYSTICK_AXIS:
            COM_EVENT_DISPATCH_JOYSTICK(event);
            break;
        case SE_CONSOLE:
            /* Retail adds the payload without validating it (0x0043aca1). */
            Cbuf_AddText((const char *)event.payload);
            COM_EVENT_FREE_PAYLOAD(event.payload);
            Cbuf_AddText("\n");
            break;
        case SE_PACKET:
            /* Retail reads the address and length without a NULL or minimum
             * length test; only the unsigned size test remains (0x0043aceb). */
            from = *(netadr_t *)event.payload;
            message.cursize = event.payloadLength - sizeof(from);
            if ((unsigned)message.cursize > (unsigned)message.maxsize) {
                COM_EVENT_FREE_PAYLOAD(event.payload);
                Com_Printf("Com_EventLoop: oversize packet\n");
                break;
            }
            memcpy(message.data, (uint8_t *)event.payload + sizeof(from), message.cursize);
            COM_EVENT_FREE_PAYLOAD(event.payload);
            if (com_sv_running->integer)
                Com_RunAndTimeServerPacket(&from, &message);
            else
                COM_EVENT_DISPATCH_CLIENT_PACKET(from, message, event.time);
            break;
        }
    }
}

/* CoDUOMP.exe 0x0043aea0; coduo_lnxded 0x0807123e. */
int32_t Com_Milliseconds(void)
{
    sysEvent_t ev;

    do {
        ev = Com_GetRealEvent();
        if (ev.type != SE_NONE) {
            Com_PushEvent(&ev);
        }
    } while (ev.type != SE_NONE);

    return ev.time;
}

/* CoDUOMP.exe 0x0043aef0; coduo_lnxded 0x0807126f. */
void Com_PumpMessageLoop(void)
{
    for (;;) {
        const sysEvent_t event = Com_GetRealEvent();

        if (event.type == SE_NONE) {
            return;
        }
        Com_PushEvent(&event);
    }
}
