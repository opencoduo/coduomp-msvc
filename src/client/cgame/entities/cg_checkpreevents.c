// Source: uo_cgame_mp_x86.dll 0x300239e0..0x30023ae9
//
// CG_CheckPreEvents — fire the events queued on one client entity's
// embedded model sub-entity since the last time it was checked. This is the
// corpse-model / DObj analogue of CG_CheckEvents (0x300238e0): byte-for-byte the
// same event-ring algorithm, but reading the entityState-shaped event fields that
// live inside cent->corpseModelInfo (entityState_t at cent +0xf4) and
// dispatching each event through CG_EntityPreEvent (0x30023690) rather than
// CG_EntityEvent. The two functions form the parent/model pair that mirrors the
// engine's currentState.eType-and-events[] event machinery.
//
//   - A pure event sub-entity (corpseModelInfo.eType > ET_EVENTS) carries exactly
//     one event encoded as (eType - ET_EVENTS); it is fired once and latched via
//     modelPreviousEvent (cent +0x1f4) so it never replays.
//   - Otherwise the model record has a queued-event ring (events[]/eventParms[],
//     MAX_ENTITY_EVENTS entries). The function dispatches every event in the
//     (modelPreviousEvent, eventSequence] span, writing each event's parm into
//     corpseModelInfo.eventParm (cent +0x198) for the dispatcher, then advances
//     modelPreviousEvent to eventSequence. It saves and restores the PARENT
//     entity's currentState.eventParm low byte (cent +0xa4) across the loop —
//     note this is the parent field at +0xa4, distinct from the model field at
//     +0x198 written per-event; both writes are exactly as the machine code does.
//
// The behavior is exactly CG_CheckEvents specialized to the model sub-entity. The
// Mac CG_CheckPreEvents has the identical two-callee set and multiplicity:
// CG_CalcEntityLerpPositions and CG_EntityPreEvent are each called on the same
// single-event and event-ring paths. This resolves the source name.
//
// Register ABI (compiler-chosen): the entity `cent` arrives in ESI and is never
// reloaded from the stack (the PUSH ECX at entry is just a scratch slot balanced
// by the POP ECX epilogue). CG_CalcEntityLerpPositions takes cent as one
// caller-cleaned stack arg; CG_EntityPreEvent takes cent in EAX with the event
// id and event parm as two caller-cleaned stack args. Both callees end in a plain
// RET, so the ESI-in argument and stack cleanup are ABI details, expressed here as
// an ordinary one-parameter C function.

#include "client/cgame/client_recovered.h"

#include <stdint.h>

/* Ring index mask: (sequence & 3), MAX_ENTITY_EVENTS - 1. Proven at 0x30023aa2
 * (AND EAX,0x3). */
enum { MODEL_EVENT_RING_MASK = MAX_ENTITY_EVENTS - 1 };

/* One ring-counter period rolled off modelPreviousEvent when eventSequence has
 * wrapped below it (ADD ECX,0xffffff00 == subtract 0x100). Proven at 0x30023a45. */
enum { MODEL_EVENT_SEQUENCE_PERIOD = 0x100 };

void CG_CheckPreEvents(centity_t *cent)
{
    int eventSequence;
    int i;
    unsigned char eventParm;

    // 0x300239e1: an event-only model sub-entity fires its encoded event once.
    if (cent->corpseModelInfo.eType > ET_EVENTS) {
        if (cent->modelPreviousEvent) {
            return;
        }
        cent->modelPreviousEvent = 1;
        CG_CalcEntityLerpPositions(cent);
        CG_EntityPreEvent(cent, cent->corpseModelInfo.eType - ET_EVENTS, 0);
        return;
    }

    // 0x30023a27: otherwise replay the queued event ring, ET-style.
    eventSequence = cent->corpseModelInfo.eventSequence;
    if (!eventSequence) {
        cent->modelPreviousEvent = 0;
        return;
    }

    // 0x30023a41: the sequence wrapped below the last one seen.
    if (eventSequence < cent->modelPreviousEvent) {
        cent->modelPreviousEvent -= MODEL_EVENT_SEQUENCE_PERIOD;
    }

    // 0x30023a5b: never replay more than MAX_ENTITY_EVENTS events.
    if (eventSequence - cent->modelPreviousEvent > MAX_ENTITY_EVENTS) {
        cent->modelPreviousEvent = eventSequence - MAX_ENTITY_EVENTS;
    }

    // 0x30023a69: nothing new.
    if (cent->modelPreviousEvent >= eventSequence) {
        cent->modelPreviousEvent = eventSequence;
        return;
    }

    CG_CalcEntityLerpPositions(cent);

    // 0x30023a8d: the dispatcher reads currentState.eventParm; keep the parent's
    // low byte and restore it afterwards.
    eventParm = cent->currentState.eventParm;
    for (i = cent->modelPreviousEvent; i != cent->corpseModelInfo.eventSequence; i++) {
        int event = cent->corpseModelInfo.eventBits[i & MODEL_EVENT_RING_MASK];
        int parm = cent->corpseModelInfo.eventParmBitsRing[i & MODEL_EVENT_RING_MASK];
        cent->corpseModelInfo.eventParmBits = parm;
        CG_EntityPreEvent(cent, event, parm);
    }
    cent->currentState.eventParm = eventParm;
    cent->modelPreviousEvent = cent->corpseModelInfo.eventSequence;
}
