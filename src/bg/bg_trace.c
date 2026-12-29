#include "bg_pmove.h"

/* Windows game RVA 0x8030; the trace/touch cluster is described in bg_pmove_core.c. */
void PM_trace(trace_t *results, const vec3_t start, const vec3_t mins,
              const vec3_t maxs, const vec3_t end, int32_t passEntityNum,
              int32_t traceType)
{
    pm->trace(results, start, mins, maxs, end, passEntityNum, traceType);

    if (results->startsolid != 0 &&
        (results->contents & (int32_t)CONTENTS_BODY) != 0) {
        PM_AddTouchEnt(results->entityNum);
        pm->traceMask = (int32_t)(
            (uint32_t)pm->traceMask & ~CONTENTS_BODY);
        traceType = (int32_t)(
            (uint32_t)traceType & ~CONTENTS_BODY);
        pm->trace(results, start, mins, maxs, end, passEntityNum, traceType);
    }
}
