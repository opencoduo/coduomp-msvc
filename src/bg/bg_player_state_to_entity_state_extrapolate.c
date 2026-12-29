// Authoritative bodies: uo_cgame_mp_x86.dll 0x30006980,
// uo_game_mp_x86.dll 0x20006720, game.mp.uo.i386.so RVA 0x00021028.
//
// BG_PlayerStateToEntityStateExtrapolate -- project playerState into an
// entityState whose position is extrapolated for 50 milliseconds. Although
// much of this resembles BG_PlayerStateToEntityState, the retail function has
// its own complete body and several behaviorally different paths. Keep it
// independent so those differences remain visible and auditable.

#include "bg_player_state.h"
#include "bg_player_state_services.h"
#include "bg_pmove.h"
#include "math/q_math.h"

#include <stddef.h>
#include <stdint.h>

#define BG_EXTRAPOLATE_HALF_CIRCLE 180.0f
#define BG_EXTRAPOLATE_FULL_CIRCLE 360.0f

enum {
    BG_PLAYERSTATE_EXTRAPOLATION_MS = 50,
    BG_EXTRAPOLATE_MAX_PENDING_EVENTS = 4
};

void BG_PlayerStateToEntityStateExtrapolate(playerState_t *ps,
                                            entityState_t *es,
                                            int32_t time,
                                            qboolean snap)
{
    int32_t pendingDelta;
    int32_t cursorLead;
    uint32_t vehicleEFlags;

    bg_compat_player_state_set_entity_number(es, ps);

    es->posTrType = TR_LINEAR_STOP;
    es->origin[0] = ps->psOrigin[0];
    es->origin[1] = ps->psOrigin[1];
    es->origin[2] = ps->psOrigin[2];
    es->posTrDelta[0] = ps->velocity[0];
    es->posTrDelta[1] = ps->velocity[1];
    es->posTrDelta[2] = ps->velocity[2];
    es->posTrTime = time;
    es->posTrDuration = BG_PLAYERSTATE_EXTRAPOLATION_MS;

    es->aposTrType = TR_INTERPOLATE;
    es->angles[0] = ps->viewAngles[0];
    es->angles[1] = ps->viewAngles[1];
    es->angles[2] = ps->viewAngles[2];

    /* 0x300069e5..0x300069eb is a direct FILD/FSTP. Unlike the non-
     * extrapolating sibling, this body does not fold values above 128. */
    es->clientInfoLeanYawPayload = (float)ps->movementDir;
    es->eFlags = ps->entityStateFlags;

    /* Publish one pending predictable-event parm through the direct event
     * slot. SUB/ADD/INC are 32-bit wrapping operations in the retail ABI. */
    pendingDelta =
        (int32_t)((uint32_t)ps->oldEventIndex -
                         (uint32_t)ps->eventIndex);
    if (pendingDelta < 0) {
        int32_t behind =
            (int32_t)((uint32_t)ps->eventIndex -
                             (uint32_t)ps->oldEventIndex);
        if (behind > BG_EXTRAPOLATE_MAX_PENDING_EVENTS) {
            ps->oldEventIndex = (int32_t)(
                (uint32_t)ps->eventIndex -
                (uint32_t)BG_EXTRAPOLATE_MAX_PENDING_EVENTS);
        }
        es->eventParm =
            (uint8_t)ps->eventParms[(uint32_t)ps->oldEventIndex &
                                    (MAX_PS_EVENTS - 1)];
        ps->oldEventIndex =
            (int32_t)((uint32_t)ps->oldEventIndex + 1u);
    } else {
        es->eventParm = 0;
    }

    /* If a reset moved the producer cursor behind the consumer cursor, retail
     * first catches the consumer up to the producer. The comparison uses the
     * signed result of a wrapping 32-bit subtraction. */
    cursorLead =
        (int32_t)((uint32_t)ps->lastEventIndex -
                         (uint32_t)ps->eventIndex);
    if (cursorLead > 0) {
        ps->lastEventIndex = ps->eventIndex;
    }

    /* Transfer every event not present in the positive, sentinel-terminated
     * exclusion list. Each source event and parm is read as an unsigned byte. */
    /* The producer cursor is reloaded before the local cursor's INC. */
    {
        int32_t eventCursor = ps->lastEventIndex;
        for (; eventCursor != ps->eventIndex; eventCursor++) {
        int32_t exclusionIndex;

            uint8_t event = (uint8_t)ps->events[eventCursor & (MAX_PS_EVENTS - 1)];

            BG_PLAYER_EVENT(es->number, event);

            exclusionIndex = 0;
            while (pEventSingleClientList[exclusionIndex] > 0 &&
                   pEventSingleClientList[exclusionIndex] != event) {
                exclusionIndex++;
            }

            if (pEventSingleClientList[exclusionIndex] < 0) {
                /* Win32 game retains the event byte across the recoil callback
                 * and scan, then reloads eventSequence for the parm store. */
                es->events[es->eventSequence & (MAX_PS_EVENTS - 1)] = event;
                es->eventParms[es->eventSequence & (MAX_PS_EVENTS - 1)] =
                    (uint8_t)ps->eventParms[eventCursor & (MAX_PS_EVENTS - 1)];
                es->eventSequence++;
            }
        }
    }

    ps->lastEventIndex = ps->eventIndex;
    es->weapon = (uint8_t)ps->currentWeapon;
    es->groundEntityNum = (uint16_t)ps->groundEntityNum;

    es->eType = (ps->playerStateFlags & PSF_PLAYER_ENTITY_MASK) != 0
                    ? ET_PLAYER
                    : ET_INVISIBLE;

    /* Snapping occurs only after the complete event projection, and applies to
     * both the copied origin and the copied angles. */
    if (snap) {
        es->origin[0] = (float)(int32_t)es->origin[0];
        es->origin[1] = (float)(int32_t)es->origin[1];
        es->origin[2] = (float)(int32_t)es->origin[2];
        es->angles[0] = (float)(int32_t)es->angles[0];
        es->angles[1] = (float)(int32_t)es->angles[1];
        es->angles[2] = (float)(int32_t)es->angles[2];
    }

    es->legsAnim = ps->legsAnim;
    es->torsoAnim = ps->torsoAnim;
    es->clientNum = ps->psClientNum;

    vehicleEFlags = ps->entityStateFlags;
    if ((vehicleEFlags & EF_RESTRICTED_MASK) != 0) {
        es->vehicleEntityNum = ps->viewLockedEntityNum;
    }

    /* Replace the 3-bit position, 3-bit type, and 2-bit motion fields in the
     * already-existing packed word, preserving the other bits at each step. */
    es->vehicleAnimState = (es->vehicleAnimState & ~VEHICLE_ANIM_STATE_POS_MASK) | (ps->vehiclePosition << VEHICLE_ANIM_STATE_POS_SHIFT);
    es->vehicleAnimState = (es->vehicleAnimState & ~VEHICLE_ANIM_STATE_TYPE_MASK) | (ps->vehicleType << VEHICLE_ANIM_STATE_TYPE_SHIFT);
    es->vehicleAnimState = (es->vehicleAnimState & ~VEHICLE_ANIM_STATE_MOTION_MASK) | (ps->vehicleMotion << VEHICLE_ANIM_STATE_MOTION_SHIFT);

    if (ps->pmType >= PM_TYPE_DEAD) {
        es->eFlags |= EF_DEAD;
    } else {
        es->eFlags &= ~EF_DEAD;
    }

    if ((ps->playerStateFlags & PMF_ADS) != 0) {
        es->eFlags |= EF_ADS;
    } else {
        es->eFlags &= ~EF_ADS;
    }

    es->leanf = ps->leanFraction;

    /* The extrapolating path has no viewHeightLerpTime==0 shortcut. It spills
     * both integer operands to binary32 before dividing, then spills the
     * quotient to binary32 before either clamp comparison. */
    if (PM_GetEffectiveStance(ps) == EFFECTIVE_STANCE_PRONE) {
        /* 0x30006c7e compares against proneViewHeight (+0x574) first;
         * 0x30006c92 then compares against crouchViewHeight (+0x578). */
        int32_t duration = PM_GetViewHeightLerpTime(ps, ps->viewHeightLerpTarget, ps->viewHeightLerpDown);

        float fraction = (float)(ps->commandTime - ps->viewHeightLerpTime) / (float)duration;

        if (fraction < 0.0f) {
            fraction = 0.0f;
        } else if (fraction > 1.0f) {
            fraction = 1.0f;
        }

        if (ps->viewHeightLerpDown == 0) {
            fraction = 1.0f - fraction;
        }

        es->viewAngles[0] = fraction * ps->torsoHeight;
        /* Both packed-angle conversions occur inline before their separate fraction scales. */
        {
            float normalized = AngleNormalize360(ps->torsoPitch);
            if (normalized > BG_EXTRAPOLATE_HALF_CIRCLE) {
                normalized -= BG_EXTRAPOLATE_FULL_CIRCLE;
            }
            es->viewAngles[1] = normalized * fraction;
        }
        {
            float normalized = AngleNormalize360(ps->waistPitch);
            if (normalized > BG_EXTRAPOLATE_HALF_CIRCLE) {
                normalized -= BG_EXTRAPOLATE_FULL_CIRCLE;
            }
            es->viewAngles[2] = normalized * fraction;
        }
    } else {
        es->viewAngles[0] = 0.0f;
        es->viewAngles[1] = 0.0f;
        es->viewAngles[2] = 0.0f;
    }
}
