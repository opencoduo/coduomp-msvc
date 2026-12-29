#include "com_event_queue.h"

#include "com_startup_commands.h"
#include "filesystem/filesystem.h"
#include "net_types.h"
#include "q_memory.h"
#include "qcommon_limits.h"
#include "q_shared_types.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    COM_JOURNAL_MODE_RECORD = 1,
    COM_JOURNAL_MODE_REPLAY = 2,
    COM_PUSH_EVENT_QUEUE_MASK = SYS_EVENT_QUEUE_COUNT - 1
};

/* External so the comparator can name the retail objects 0x0389fd20 and
 * 0x0389fd24. */
static sysEvent_t com_pushedEvents[SYS_EVENT_QUEUE_COUNT]; /* Quake 3 name; region 1 0x00980680 */
extern int32_t com_pushEventHead;
extern int32_t com_pushEventTail;
/* Com_PushEvent's overflow-warning latch (Quake 3's `static int printedWarning = 0`), region 2 0x0389fd3c. */
qboolean com_pushEventOverflowed = qfalse;

sysEvent_t Sys_GetEvent(void);
void Com_Error(errorParm_t code, const char *format, ...);
void Com_Printf(const char *format, ...);

/* Source: CoDUOMP.exe 0x0043a7d0. Retail reads and writes the 24-byte event
 * record directly and allocates the journaled payload without validating
 * the record's type or length (0x0043a810..0x0043a81f). */
sysEvent_t Com_GetRealEvent(void)
{
    int32_t r;
    sysEvent_t ev;

    if (com_journal->integer == COM_JOURNAL_MODE_REPLAY) {
        r = FS_Read(&ev, sizeof(ev), com_journalFile);
        if (r != sizeof(ev))
            Com_Error(ERR_FATAL, "EXE_ERR_JOURNAL_FILE_READ");
        if (ev.payloadLength) {
            ev.payload = Z_MallocInternal(ev.payloadLength);
            r = FS_Read(ev.payload, ev.payloadLength, com_journalFile);
            if (r != ev.payloadLength)
                Com_Error(ERR_FATAL, "EXE_ERR_JOURNAL_FILE_READ");
        }
    } else {
        ev = Sys_GetEvent();
        if (com_journal->integer == COM_JOURNAL_MODE_RECORD) {
            r = FS_Write(&ev, sizeof(ev), com_journalFile);
            if (r != sizeof(ev))
                Com_Error(ERR_FATAL, "EXE_ERR_JOURNAL_FILE_WRITE");
            if (ev.payloadLength) {
                r = FS_Write(ev.payload, ev.payloadLength, com_journalFile);
                if (r != ev.payloadLength)
                    Com_Error(ERR_FATAL, "EXE_ERR_JOURNAL_FILE_WRITE");
            }
        }
    }
    return ev;
}

/*
 * Original complete-array clears at CoDUOMP.exe 0x0043a940 and
 * coduo_lnxded 0x08070cfe. The Mac client has no distinct symbol for this
 * startup-only operation; the role name distinguishes it from the canonical
 * Com_InitPushEvent queue-drain function below.
 */
void Com_ClearPushEventsForStartup(void)
{
    memset(com_pushedEvents, 0, sizeof(com_pushedEvents));
    com_pushEventHead = 0;
    com_pushEventTail = 0;
}

/* CoDUOMP.exe 0x0043a960; coduo_lnxded 0x08070d36. */
void Com_PushEvent(const sysEvent_t *event)
{
    sysEvent_t *const slot =
        &com_pushedEvents[com_pushEventHead & COM_PUSH_EVENT_QUEUE_MASK];

    if (com_pushEventHead - com_pushEventTail >= SYS_EVENT_QUEUE_COUNT) {
        if (com_pushEventOverflowed == qfalse) {
            com_pushEventOverflowed = qtrue;
            Com_Printf("WARNING: Com_PushEvent overflow\n");
        }
        if (slot->payload != NULL) {
            Z_FreeInternal(slot->payload);
        }
        ++com_pushEventTail;
    } else {
        com_pushEventOverflowed = qfalse;
    }

    *slot = *event;
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    ++com_pushEventHead;
}

/*
 * The Mac client names this queue-drain operation Com_InitPushEvent. Its
 * Windows and Linux bodies are at 0x0043aa00 and 0x08070de6 respectively.
 */
void Com_InitPushEvent(void)
{
    while (com_pushEventHead > com_pushEventTail) {
        const sysEvent_t event =
            com_pushedEvents[com_pushEventTail & COM_PUSH_EVENT_QUEUE_MASK];

        ++com_pushEventTail;
        if (event.payload != NULL) {
            Z_FreeInternal(event.payload);
        }
    }
}

/* CoDUOMP.exe 0x0043aa70; coduo_lnxded 0x08070e61. */
sysEvent_t Com_GetEvent(void)
{
    if (com_pushEventHead > com_pushEventTail) {
        /* Retail increments, stores and re-decrements the tail (0x0043aa82). */
        com_pushEventTail++;
        return com_pushedEvents[(com_pushEventTail - 1) & COM_PUSH_EVENT_QUEUE_MASK];
    }

    return Com_GetRealEvent();
}

