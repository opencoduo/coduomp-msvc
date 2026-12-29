#include "bg_pmove.h"

#include "bg_player_state.h"

#include <stddef.h>
#include <stdint.h>


/*
 * The complete PM trace/touch primitive cluster is shared by Windows cgame,
 * Windows game, and Linux game.  The two Windows blocks are instruction-
 * identical apart from the pm global address:
 *
 *   uo_cgame_mp_x86.dll  0x30008280..0x300083d7
 *   uo_game_mp_x86.dll   0x20008030..0x20008187
 *
 * Linux retains the same operations at RVAs 0x00023174..0x000233e0.  Its
 * PM_ClipVelocity alone has a different floating-point realization, preserved
 * below as a complete behavior-selected body.
 */

void PM_AddEvent(int32_t event)
{
    BG_AddPredictableEventToPlayerstate(event, 0, pm->ps);
}

void PM_AddTouchEnt(int32_t entityNum)
{
    int32_t appendIndex;
    int32_t index;

    /* All three bodies compare against 0x3fe (ENTITYNUM_WORLD).  The former
     * Linux recovered ENTITYNUM_NONE spelling was a transcription error. */
    if (entityNum == ENTITYNUM_WORLD) {
        return;
    }

    appendIndex = pm->numtouch;
    if (appendIndex == PM_MAX_TOUCH_ENTS) {
        return;
    }

    for (index = 0; index < pm->numtouch; ++index) {
        if (pm->impactEntityNums[index] == entityNum) {
            return;
        }
    }

    pm->impactEntityNums[appendIndex] = entityNum;
    pm->numtouch = (int32_t)((uint32_t)pm->numtouch + 1u);
}

void PM_ClipVelocity(const vec3_t input, const vec3_t normal, vec3_t output, float overbounce)
{
    /* Both Windows modules accumulate Y, Z, X and retain the x87 value through
     * the scale and three output expressions.  The original process control
     * word supplies PC=53; the native intermediate must retain x87 precision. */
    float backoff;
    float change;
    int32_t lane;

    backoff = input[0] * normal[0] + input[1] * normal[1] + input[2] * normal[2];
    if (backoff < 0.0f) {
        backoff *= overbounce;
    } else {
        backoff /= overbounce;
    }
    for (lane = 0; lane < 3; ++lane) {
        change = normal[lane] * backoff;
        output[lane] = input[lane] - change;
    }
}

typedef char bg_pmove_trace_mask_offset[
    offsetof(pmove_t, traceMask) == 0x34 ? 1 : -1];
typedef char bg_pmove_numtouch_offset[
    offsetof(pmove_t, numtouch) == 0x54 ? 1 : -1];
typedef char bg_pmove_touch_list_offset[
    offsetof(pmove_t, impactEntityNums) == 0x58 ? 1 : -1];
typedef char bg_pmove_trace_callback_offset[
    offsetof(pmove_t, trace) == 0x104 ? 1 : -1];
