#include "bg_pmove.h"
#include "math/q_math.h"

/* Win32 PM_CheckLadderMove RVA 0xd6d0, 835 bytes. Candidate separate
 * translation unit: ordinary evaluation retains the live contact probes. */
void PM_CheckLadderMove(void)
{
    float traceDistance;
    qboolean wasOnLadder;
    qboolean ladderWithoutGround;
    int32_t sinceLastJump;
    vec3_t probeDirection;
    vec3_t end;
    vec3_t probeMins;
    vec3_t probeMaxs;
    trace_t trace;
    if (pm->ps->pmTime != 0 &&
        (pm->ps->playerStateFlags & PMF_LADDER_TIMER_BLOCK_MASK) != 0) {
        return;
    }

    traceDistance = pml.walking != 0 ? 8.0f : 30.0f;
    wasOnLadder =
        (pm->ps->playerStateFlags & PMF_LADDER) != 0 ? qtrue : qfalse;
    ladderWithoutGround =
        wasOnLadder != qfalse && pm->ps->groundEntityNum == ENTITYNUM_NONE
            ? qtrue : qfalse;

    if (ladderWithoutGround != qfalse) {
        probeDirection[0] = -pm->ps->ladderNormal[0];
        probeDirection[1] = -pm->ps->ladderNormal[1];
        probeDirection[2] = -pm->ps->ladderNormal[2];
    } else {
        probeDirection[0] = pml.forward[0];
        probeDirection[1] = pml.forward[1];
        probeDirection[2] = 0.0f;
        (void)VectorNormalize(probeDirection);
    }

    pm->ps->playerStateFlags &= ~(uint32_t)PMF_LADDER;

    if (pm->ps->pmType >= PM_TYPE_DEAD) {
        pm->ps->groundEntityNum = ENTITYNUM_NONE;
        pml.groundPlane = 0;
        pml.groundLiftFlag = 0;
        pml.walking = 0;
        return;
    }

    if (PM_GetEffectiveStance(pm->ps) == EFFECTIVE_STANCE_PRONE) {
        return;
    }

    sinceLastJump = pm->command.commandTime - pm->ps->lastJumpCommandTime;

    if (sinceLastJump < pm_ladderJumpTime) {
        return;
    }

    probeMins[0] = pm->mins[0];
    probeMins[1] = pm->mins[1];
    probeMins[2] = pm->mins[2];
    probeMins[0] += 6.0f;
    probeMins[1] += 6.0f;
    probeMins[2] = 8.0f;
    probeMaxs[0] = pm->maxs[0];
    probeMaxs[1] = pm->maxs[1];
    probeMaxs[2] = pm->maxs[2];
    probeMaxs[0] -= 6.0f;
    probeMaxs[1] -= 6.0f;
    if (probeMaxs[2] < 8.0f) {
        probeMaxs[2] = 8.0f;
    }

    end[0] = probeDirection[0] * traceDistance + pm->ps->psOrigin[0];
    end[1] = probeDirection[1] * traceDistance + pm->ps->psOrigin[1];
    end[2] = probeDirection[2] * traceDistance + pm->ps->psOrigin[2];

    PM_trace(&trace, pm->ps->psOrigin, probeMins, probeMaxs, end,
             pm->ps->psClientNum, pm->traceMask);

    if (trace.fraction < 1.0f &&
        (trace.surfaceFlags & SURF_LADDER) != 0 &&
        (pml.walking == 0 || pm->command.forwardmove > 0)) {
        pm->ps->ladderNormal[0] = trace.normal[0];
        pm->ps->ladderNormal[1] = trace.normal[1];
        pm->ps->ladderNormal[2] = trace.normal[2];

        if (wasOnLadder != qfalse) {
            pm->ps->playerStateFlags |= PMF_LADDER;
            return;
        }

        probeDirection[0] = -pm->ps->ladderNormal[0];
        probeDirection[1] = -pm->ps->ladderNormal[1];
        probeDirection[2] = -pm->ps->ladderNormal[2];

        end[0] = probeDirection[0] * traceDistance + pm->ps->psOrigin[0];
        end[1] = probeDirection[1] * traceDistance + pm->ps->psOrigin[1];
        end[2] = probeDirection[2] * traceDistance + pm->ps->psOrigin[2];

        PM_trace(&trace, pm->ps->psOrigin, probeMins, probeMaxs, end,
                 pm->ps->psClientNum, pm->traceMask);
        if (trace.fraction < 1.0f &&
            (trace.surfaceFlags & SURF_LADDER) != 0) {
            pm->ps->playerStateFlags |= PMF_LADDER;
            return;
        }
    }

    if (ladderWithoutGround != qfalse) {
        (void)BG_AnimScriptEvent(pm->ps, ANIM_EVENT_JUMP, qfalse, qtrue);
    }
}
