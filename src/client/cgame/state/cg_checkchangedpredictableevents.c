// Source: uo_cgame_mp_x86.dll 0x30034f50..0x30034fd7

#include "../client_recovered.h"

/* Re-dispatch predicted events whose value changed after prediction.  Only
 * events still represented by the 16-entry prediction history can be checked. */
void CG_CheckChangedPredictableEvents(playerState_t *ps)
{
    int i;
    int event;
    centity_t *cent;

    cent = &cg.predictedPlayerEntity;
    for (i = ps->eventIndex - MAX_PS_EVENTS; i < ps->eventIndex; i++) {
        if (i >= cg.eventSequence) {
            continue;
        }
        /* Only events still held in the prediction history can be compared. */
        if (i > cg.eventSequence - MAX_PREDICTED_EVENTS) {
            /* The new playerstate event differs from the one predicted. */
            if (ps->events[i & (MAX_PS_EVENTS - 1)] != cg.predictableEvents[i & (MAX_PREDICTED_EVENTS - 1)]) {
                event = ps->events[i & (MAX_PS_EVENTS - 1)];
                cent->currentState.eventParm = ps->eventParms[i & (MAX_PS_EVENTS - 1)];
                CG_EntityEvent(cent, event, qtrue);

                cg.predictableEvents[i & (MAX_PREDICTED_EVENTS - 1)] = event;

                if (cg_showmiss.integer) {
                    CG_Printf("WARNING: changed predicted event\n");
                }
            }
        }
    }
}
