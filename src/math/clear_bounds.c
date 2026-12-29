/* ClearBounds .. AxisCopy: retail-order piece of q_math.c; q_math.c includes it in place
 * unless Q_UNIT_PIECES is defined. */
#include "q_math.h"
#include "vector_macros.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#pragma intrinsic(acos, sqrt)

#ifndef Q_MATH_C_DECLS
#define Q_MATH_C_DECLS

/* Canonical Quake all-zero vector.  The original images retain identical
 * three-binary32 storage at CoDUOMP.exe 0x0058ec58,
 * uo_cgame_mp_x86.dll 0x30071f58, coduo_lnxded 0x080dd708, and in both game
 * modules.  Consumers take its address as a const vec3_t. */
const vec3_t vec3_origin = {0.0f, 0.0f, 0.0f};
#endif

/*
 * The authoritative bodies agree on both sentinel bit patterns and reverse
 * lane store order:
 *
 *   CoDUOMP.exe                 0x00433f30
 *   uo_cgame_mp_x86.dll        0x3004c090
 *   uo_ui_mp_x86.dll           0x400040a0
 *   uo_game_mp_x86.dll         0x200190e0
 *   coduo_lnxded               0x0806a164
 *   game.mp.uo.i386.so         0x0003df31
 *
 * The stores are raw dword moves in every authoritative body.  The supporting
 * Mac engine body at PEF file offset 0x000db9d0 loads and stores the same two
 * binary32 values in the same lane order.  coduo_lnxded loads each sentinel
 * once and stores lanes 2, 1, 0: the chained Quake 3 assignment.
 */
#define CLEAR_BOUNDS_EXTENT 262144.0f

void ClearBounds(vec3_t mins, vec3_t maxs)
{
    mins[0] = mins[1] = mins[2] = CLEAR_BOUNDS_EXTENT;
    maxs[0] = maxs[1] = maxs[2] = -CLEAR_BOUNDS_EXTENT;
}

/*
 * All six authoritative AddPointToBounds bodies visit lanes 0, 1, 2, test the
 * minimum before the maximum, and copy an accepted component as a raw dword:
 *
 *   CoDUOMP.exe                 0x00433f50
 *   uo_cgame_mp_x86.dll        0x3004c0b0
 *   uo_ui_mp_x86.dll           0x400040c0
 *   uo_game_mp_x86.dll         0x20019100
 *   coduo_lnxded               0x0806a19f
 *   game.mp.uo.i386.so         0x0003df7b
 *
 * Windows uses FCOMP while Linux uses FUCOMPP.  Both classify an unordered
 * comparison as false and leave the bound unchanged; that lowering difference
 * does not require platform-specific source.  Re-reading point for each
 * comparison and copy preserves the original behavior for overlapping arrays.
 */
void AddPointToBounds(const vec3_t v, vec3_t mins, vec3_t maxs)
{
    if (v[0] < mins[0]) {
        mins[0] = v[0];
    }
    if (v[0] > maxs[0]) {
        maxs[0] = v[0];
    }
    if (v[1] < mins[1]) {
        mins[1] = v[1];
    }
    if (v[1] > maxs[1]) {
        maxs[1] = v[1];
    }
    if (v[2] < mins[2]) {
        mins[2] = v[2];
    }
    if (v[2] > maxs[2]) {
        maxs[2] = v[2];
    }
}

/*
 * The four-vector body is ExpandBounds, with source bounds first and the
 * destination bounds second.  That identity and argument order are explicit
 * in both Linux ABIs and the supporting Mac engine symbol/body; the Windows
 * bodies are instruction-identical at:
 *
 *   CoDUOMP.exe                 0x00433fc0
 *   uo_cgame_mp_x86.dll        0x3004c120
 *   uo_ui_mp_x86.dll           0x40004130
 *   uo_game_mp_x86.dll         0x20019170
 *   coduo_lnxded               0x0806a288
 *   game.mp.uo.i386.so         0x0003e064
 *
 * Lanes, minimum-before-maximum order, raw accepted-value copies, and overlap
 * behavior match AddPointToBounds above.  The Windows FCOMP/Linux FUCOMPP
 * lowering does not change the decisions or stored results.
 */
void ExpandBounds(const vec3_t addMins, const vec3_t addMaxs,
                  vec3_t mins, vec3_t maxs)
{
    {
        int32_t lane = 0;
        for (; lane < 3; ++lane) {
            uint32_t component;

            if (mins[lane] > addMins[lane]) {
                memcpy(&component, &addMins[lane], sizeof(component));
                memcpy(&mins[lane], &component, sizeof(component));
            }
            if (maxs[lane] < addMaxs[lane]) {
                memcpy(&component, &addMaxs[lane], sizeof(component));
                memcpy(&maxs[lane], &component, sizeof(component));
            }
        }
    }
}

/*
 * The retained original bodies agree on matrix layout and lane order:
 *
 *   CoDUOMP.exe                 0x00434030, 0x00434060
 *   uo_cgame_mp_x86.dll        0x3004c190, 0x3004c1c0
 *   uo_ui_mp_x86.dll           0x400041a0, 0x400041d0
 *   uo_game_mp_x86.dll         0x200191e0, 0x20019210
 *   coduo_lnxded               0x0806a371, 0x0806a3df
 *   game.mp.uo.i386.so         0x0003e14d, 0x0003e1bb
 *
 * AxisClear writes binary32 1.0 on the diagonal and positive zero elsewhere.
 * AxisCopy moves nine raw 32-bit words in ascending lane order.  The supporting
 * Mac cgame retains both functions (PEF file offsets 0x15020 and 0x14fc0); Mac
 * UI retains AxisClear (0x570), and the Mac engine retains AxisCopy (0xdb830).
 * Their PowerPC bodies use scalar/pair floating loads and stores but perform no
 * arithmetic.  They produce the same result for disjoint or identical matrices;
 * Linux and Windows establish the ascending raw-word behavior used here.
 */
void AxisClear(axis_t axis)
{
    axis[0][0] = 1.0f;
    axis[0][1] = 0.0f;
    axis[0][2] = 0.0f;
    axis[1][0] = 0.0f;
    axis[1][1] = 1.0f;
    axis[1][2] = 0.0f;
    axis[2][0] = 0.0f;
    axis[2][1] = 0.0f;
    axis[2][2] = 1.0f;
}

void AxisCopy(const axis_t input, axis_t output)
{
    /* Quake 3 q_math.c body (image-identical to nine
     * element statements in every module). */
    VectorCopy(input[0], output[0]);
    VectorCopy(input[1], output[1]);
    VectorCopy(input[2], output[2]);
}
