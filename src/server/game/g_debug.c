/*
 * Retail game g_debug translation unit (0x200269a0..0x20026d60): functions in
 * retail address order.
 */
#include <math.h>
#include <stdint.h>
#include "game_functions.h"
#include "game_globals.h"
#include "level_locals.h"
#include "recovered_game.h"
#include "math/q_math.h"

/* ---- declarations of the former debug_draw.c ---- */
#define DEBUG_CIRCLE_SEGMENTS 16
#define DEBUG_CIRCLE_STEP_RADIANS 0.39269908169872414f /* Win32 binary32 0x3ec90fdb */
#define DEBUG_PI 3.141592653589793f /* Win32 binary32 0x40490fdb */
#define DEBUG_DEGREES_PER_HALF_CIRCLE 180.0f /* Win32 uses its binary32 reciprocal */
#define DEBUG_DEGREES_PER_CIRCLE 360.0f

void trap_AddDebugLine(const float *start, const float *end, const float *color,
                              int depthTest, int duration);

/* Functions used before their definition in retail order. */
void G_DebugCircleEx(const float *center, float radius, const float *normal, const float *color, int depthTest, int duration);


static const int debugBoxEdges[12][2] = {
    {0, 1},
    {0, 2},
    {0, 4},
    {1, 3},
    {1, 5},
    {2, 3},
    {2, 6},
    {3, 7},
    {4, 5},
    {4, 6},
    {5, 7},
    {6, 7},
};

/* Win32 0x269a0..0x269b8 forwards all five debug-line arguments in order. */
/* Win32 RVA 0x269a0 G_DebugLine */
void G_DebugLine(const float *start, const float *end, const float *color, int depthTest,
                 int duration)
{
    trap_AddDebugLine(start, end, color, depthTest, duration);
}

/* Win32 0x269c0..0x26a3d selects eight corners by axis bits and emits the
 * twelve edge pairs from the table at RVA 0x6fa88. */
/* Win32 RVA 0x269c0 G_DebugBox */
void G_DebugBox(const float *mins, const float *maxs, const float *color, int depthTest,
                int duration)
{
    vec3_t corners[8];

    {
        int corner = 0;
        for (; corner < 8; corner++) {
            {
                int axis = 0;
                for (; axis < 3; axis++) {
                    corners[corner][axis] = ((corner >> axis) & 1) ? maxs[axis] : mins[axis];
                }
            }
        }
    }

    {
        unsigned int edge = 0;
        for (; edge < 12; edge++) {
            G_DebugLine(corners[debugBoxEdges[edge][0]], corners[debugBoxEdges[edge][1]],
                        color, depthTest, duration);
        }
    }
}

/* Win32 0x26a40..0x26aba chooses the up vector or center minus the first
 * client's view origin, then calls G_DebugCircleEx. */
/* Win32 RVA 0x26a40 G_DebugCircle */
void G_DebugCircle(const float *center, float radius, const float *color, int depthTest,
                   qboolean useUpNormal, int duration)
{
    vec3_t normal;

    if (useUpNormal) {
        normal[0] = 0.0f;
        normal[1] = 0.0f;
        normal[2] = 1.0f;
    } else {
        vec3_t viewOrigin;
        const gclient_t *client = level.clients;

        viewOrigin[0] = client->ps.psOrigin[0];
        viewOrigin[1] = client->ps.psOrigin[1];
        viewOrigin[2] = client->ps.psOrigin[2] + client->ps.viewHeightCurrent;
        normal[0] = center[0] - viewOrigin[0];
        normal[1] = center[1] - viewOrigin[1];
        normal[2] = center[2] - viewOrigin[2];
    }

    G_DebugCircleEx(center, radius, normal, color, depthTest, duration);
}

/* Win32 0x26ac0..0x26c30 establishes the normal basis, computes sixteen
 * points with the inlined sin/cos helper, then closes the line loop. */
/* Win32 RVA 0x26ac0 G_DebugCircleEx */
void G_DebugCircleEx(const float *center, float radius, const float *normal,
                     const float *color, int depthTest, int duration)
{
    vec3_t normalizedNormal;
    vec3_t tangent;
    vec3_t bitangent;
    vec3_t points[DEBUG_CIRCLE_SEGMENTS];

    VectorNormalize2(normal, normalizedNormal);
    PerpendicularVector(tangent, normalizedNormal);
    CrossProduct(normalizedNormal, tangent, bitangent);

    {
        int index = 0;
        for (; index < sizeof(points) / sizeof(points[0]); index++) {
            float sine;
            float cosine;
            /* Win32 0x26b44..0x26b56 stores the converted index, then multiplies
             * by the binary32 step and stores the angle passed to FSINCOS. */
            float radians = (float)index;
            radians *= DEBUG_CIRCLE_STEP_RADIANS;

            BG_SinCos(radians, &sine, &cosine);
            sine *= radius;
            cosine *= radius;

            /* Win32 0x26b99..0x26bdd combines both products, adds center, then
             * stores each coordinate. Ordinary optimized float source retains
             * those intermediates across the two source-level VectorMA passes. */
            points[index][0] = center[0] + bitangent[0] * sine;
            points[index][1] = center[1] + bitangent[1] * sine;
            points[index][2] = center[2] + bitangent[2] * sine;
            points[index][0] += tangent[0] * cosine;
            points[index][1] += tangent[1] * cosine;
            points[index][2] += tangent[2] * cosine;
        }
    }

    {
        int index = 0;
        for (; index < sizeof(points) / sizeof(points[0]); index++) {
            G_DebugLine(points[index], points[(index + 1) & 0xf], color, depthTest, duration);
        }
    }
}

/* Win32 0x26c40..0x26d5a adjusts a negative range by one revolution,
 * computes sixteen points with float angle constants, and draws fifteen lines. */
/* Win32 RVA 0x26c40 G_DebugArc */
void G_DebugArc(const float *center, float radius, float startAngle, float endAngle,
                const float *color, int depthTest, int duration)
{
    vec3_t points[DEBUG_CIRCLE_SEGMENTS];
    /* Win32 0x26c46..0x26c6a compares the live step while retaining its
     * float copy for point generation; division lowers to a float reciprocal. */
    float step = (endAngle - startAngle) / (DEBUG_CIRCLE_SEGMENTS - 1);

    if (step < 0.0f) {
        startAngle -= DEBUG_DEGREES_PER_CIRCLE;
        step = (endAngle - startAngle) / (DEBUG_CIRCLE_SEGMENTS - 1);
    }

    {
        int index = 0;
        for (; index < sizeof(points) / sizeof(points[0]); index++) {
            float sine;
            float cosine;
            /* Win32 0x26cc0..0x26cdb uses float pi and the float reciprocal of
             * 180, retaining the arithmetic until the final angle store. */
            float radians = (float)(((startAngle + index * step) * DEBUG_PI) / DEBUG_DEGREES_PER_HALF_CIRCLE);

            BG_SinCos(radians, &sine, &cosine);
            /* center[k] + trig*radius MA, one store -> shim. */
            points[index][0] = (float)(center[0] + cosine * radius);
            points[index][1] = (float)(center[1] + sine * radius);
            points[index][2] = center[2];
        }
    }

    {
        int index = 0;
        for (; index < DEBUG_CIRCLE_SEGMENTS - 1; index++) {
            G_DebugLine(points[index], points[index + 1], color, depthTest, duration);
        }
    }
}
