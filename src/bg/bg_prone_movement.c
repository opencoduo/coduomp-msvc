#include "bg_pmove.h"

#include "bg_player_state.h"
#include "math/q_math.h"

#include <math.h>
#include <stddef.h>

#pragma intrinsic(fabs)

/*
 * Shared prone movement cluster.  The Windows cgame/game bodies are
 * instruction-identical apart from relocations and dependency addresses:
 *
 *   uo_cgame_mp_x86.dll  BG_CheckProne       0x30008130
 *   uo_game_mp_x86.dll   BG_CheckProne       0x20007ee0
 *   uo_cgame_mp_x86.dll  BG_CheckProneTurned 0x3000c800
 *   uo_game_mp_x86.dll   BG_CheckProneTurned 0x2000c5c0
 *   uo_cgame_mp_x86.dll  PM_UpdatePronePitch 0x3000d470
 *   uo_game_mp_x86.dll   PM_UpdatePronePitch 0x2000d220
 *
 * Linux game retains the same functions at RVAs 0x00022ff3, 0x0002b031,
 * and 0x0002c158. Those bodies provide supporting source-structure evidence;
 * this reference targets the Windows bodies using ordinary float expressions.
 * The maintained product's platform-specific precision boundaries are reviewed
 * separately from the original-compiler reconstruction.
 */

#define PRONE_BODY_HEIGHT 30.0f
#define PRONE_BODY_LENGTH 60.0f
#define PRONE_TURN_LENGTH 45.0f
#define PRONE_TURN_BLEND_ANGLE 240.0f
#define PRONE_PITCH_RATE 70.0f
#define PRONE_GROUND_NORMAL_MIN_Z 0.7f

int32_t BG_CheckProne(int32_t clientNum, const vec3_t origin,
                      float radius, float height, float yaw,
                      float *groundOffset, float *pitchDown,
                      float *pitchUp, qboolean skipInitialTrace,
                      qboolean allowFallback, const vec3_t groundNormal,
                      pm_trace_fn_t traceFunc,
                      pm_trace_fn_t traceDownFunc,
                      qboolean useAltContentMask, float proneLength,
                      pm_entity_type_fn_t entityTypeFunc)
{
    return BG_CheckProneValid(
        clientNum, origin, radius, height, yaw,
        groundOffset, pitchDown, pitchUp,
        skipInitialTrace, allowFallback, groundNormal,
        traceFunc, traceDownFunc, useAltContentMask, proneLength,
        qfalse, entityTypeFunc);
}
#ifndef BG_UNIT_PIECES
#include "bg/bg_prone_turned.c"
#endif

#ifndef BG_UNIT_PIECES
#include "bg/bg_prone_pitch.c"
#endif

