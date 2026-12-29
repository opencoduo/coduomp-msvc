#include "system_event.h"

#include "networking/net_channel.h"
#include "system_console.h"
#include "system_input.h"

#include <stdlib.h>
#include <string.h>

#include <windows.h>
#include <mmsystem.h>

enum {
    SYS_EVENT_QUEUE_MASK = SYS_EVENT_QUEUE_COUNT - 1
};

/* Quake 3 win_main.c's event queue and packet buffer (eventQue 0x0489bc60..0x0489d45f, eventHead 0x0489bc40,
 * eventTail 0x0489d464, sys_packetReceived 0x0489d480..0x048a547f): their Quake 3 names give the win_main common
 * group's order. Native records widen with their payload pointer. */
sysEvent_t eventQue[SYS_EVENT_QUEUE_COUNT];
int32_t eventHead;
int32_t eventTail;
uint8_t sys_packetReceived[MAX_MSGLEN];


/* Source: CoDUOMP.exe 0x0046ba10..0x0046bac0.
 * Name and signature: exact same-module Mac symbol Sys_QueEvent. */
void Sys_QueEvent(int32_t time, sysEventType_t type,
                  int32_t value, int32_t value2,
                  int32_t payloadLength, void *payload)
{
    sysEvent_t *event = &eventQue[eventHead & SYS_EVENT_QUEUE_MASK];

    if (eventHead - eventTail >= SYS_EVENT_QUEUE_COUNT) {
        Com_Printf("Sys_QueEvent: overflow\n");
        if (event->payload != NULL) {
            /* The PE calls its statically linked MSVC free entry at
             * 0x0056d9cf; native libc supplies that same ownership boundary. */
            free(event->payload);
        }
        ++eventTail;
    }

    ++eventHead;
    if (time == 0)
        time = (int32_t)Sys_Milliseconds();

    event->time = time;
    event->type = type;
    event->value = value;
    event->value2 = value2;
    event->payloadLength = payloadLength;
    event->payload = payload;
}

/* Source: CoDUOMP.exe 0x0046bad0..0x0046bb16.
 * Provisional role name: releases every owned payload still queued at the
 * native system-event boundary. */
void Sys_ClearEventQueue(void)
{
    while (eventHead > eventTail) {
        sysEvent_t *const event =
            &eventQue[eventTail & SYS_EVENT_QUEUE_MASK];
        ++eventTail;
        if (event->payload != NULL)
            free(event->payload);
    }
}

/* Source: CoDUOMP.exe 0x0046bb20..0x0046bb7a.
 * and PE imports
 * identifying PeekMessageA, GetMessageA, TranslateMessage, DispatchMessageA,
 * and SetThreadExecutionState.
 * Name: exact same-module Mac symbol Sys_LoadingKeepAlive (Mac calls it at the same nine sites; Mac
 * Sys_PumpEvents is Sys_GetEvent's queue fill). The Windows routine
 * services at most one pending WM_POWERBROADCAST message per call, then keeps
 * the display awake. */
void Sys_LoadingKeepAlive(void)
{
    MSG message;

    if (PeekMessageA(
            &message, NULL, WM_POWERBROADCAST, WM_POWERBROADCAST,
            PM_NOREMOVE) != FALSE &&
        GetMessageA(
            &message, NULL, WM_POWERBROADCAST, WM_POWERBROADCAST) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }

    (void)SetThreadExecutionState(ES_DISPLAY_REQUIRED);
}

/* Source: CoDUOMP.exe 0x0046bb80..0x0046bde6.
 * Name and structure-return signature: exact same-module Mac symbol
 * Sys_GetEvent. The machine code proves the two queue checks, unrestricted
 * Win32 message drain, newline removal from console events, and the packet
 * payload layout `netadr_t` followed by unread message bytes. */
sysEvent_t Sys_GetEvent(void)
{
    MSG windowMessage;
    sysEvent_t event;
    char *consoleLine;
    msg_t packetMessage;
    netadr_t packetAddress;

    if (eventHead > eventTail) {
        eventTail++;
        return eventQue[(eventTail - 1) & SYS_EVENT_QUEUE_MASK];
    }

    while (PeekMessageA(
               &windowMessage, NULL, 0, 0, PM_NOREMOVE) != FALSE) {
        if (GetMessageA(&windowMessage, NULL, 0, 0) == FALSE)
            Com_Quit_f();

        g_wv.sysMsgTime = windowMessage.time;
        TranslateMessage(&windowMessage);
        DispatchMessageA(&windowMessage);
    }

    consoleLine = Sys_ConsoleInput();
    if (consoleLine != NULL) {
        const int32_t payloadLength =
            (int32_t)strlen(consoleLine) + 1;
        char *const payload = Z_MallocInternal(
            (size_t)payloadLength);

        /* Sys_ConsoleInput includes a trailing newline. The original copies
         * through the preceding character, replaces that newline with NUL,
         * and retains strlen(line)+1 as the owned payload allocation/length. */
        Q_strncpyz(payload, consoleLine, payloadLength - 1);
        Sys_QueEvent(
            0, SE_CONSOLE, 0, 0, payloadLength, payload);
    }

    MSG_Init(
        &packetMessage, sys_packetReceived,
        (int32_t)sizeof(sys_packetReceived));

    if (Sys_GetPacket(&packetAddress, &packetMessage) != qfalse) {
        const int32_t unreadLength =
            packetMessage.cursize - packetMessage.readcount;
        const int32_t payloadLength =
            (int32_t)sizeof(packetAddress) + unreadLength;
        uint8_t *const payload = Z_MallocInternal(
            (size_t)payloadLength);

        memcpy(payload, &packetAddress, sizeof(packetAddress));
        memcpy(
            payload + sizeof(packetAddress),
            packetMessage.data + packetMessage.readcount,
            (size_t)unreadLength);
        Sys_QueEvent(
            0, SE_PACKET, 0, 0, payloadLength, payload);
    }

    if (eventHead > eventTail) {
        eventTail++;
        return eventQue[(eventTail - 1) & SYS_EVENT_QUEUE_MASK];
    }

    memset(&event, 0, sizeof(event));
    event.time = timeGetTime();
    return event;
}
