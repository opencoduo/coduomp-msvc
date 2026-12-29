// Source: uo_cgame_mp_x86.dll 0x30043190..0x300435b6
//
// CG_RailTrail -- emit rail-core local entities through CG_RailTrail2.
// Identity is proven by its sole caller in CG_EntityEvent and by the callee at
// 0x300430a0, which creates RT_RAIL_CORE local entities using the railCore shader.
//
// colorIndex 0/1/69..72 select one-segment RGB colors. Index 5 builds a 16-edge
// circle in the XY plane centered at end with radius start[0]. Index 3 builds a red
// axis-aligned box; index 2 and all remaining values build the same box in cyan.

#include "../client_recovered.h"

#include <math.h>
#include <stdint.h>
#include "math/vector_macros.h"

enum {
    RAIL_COLOR_CYAN = 0,
    RAIL_COLOR_RED = 1,
    RAIL_BOX_CYAN = 2,
    RAIL_BOX_RED = 3,
    RAIL_RING = 5,
    RAIL_COLOR_YELLOW = 69,
    RAIL_COLOR_GREEN = 70,
    RAIL_COLOR_BLUE = 71,
    RAIL_COLOR_WHITE = 72,
    RAIL_RING_SEGMENTS = 16
};

/* As in the Q3-family CG_RailTrail, origin2 is the trail start and the
 * origin its end; the ring is centred on the origin with radius origin2[0].
 * The (start, end) prototype order gives retail's LTCG argument registers:
 * the caller (0x30023208) loads the origin into ECX and origin2 into EDX. */
void CG_RailTrail(int32_t colorIndex, const vec3_t start, const vec3_t end)
{
    vec3_t color;
    vec3_t axis;
    vec3_t radial;
    vec3_t tangent;
    vec3_t points[RAIL_RING_SEGMENTS];
    vec3_t diff;
    vec3_t v1, v2, v3, v4, v5, v6;
    float radius;
    int32_t i;

    /* The chained cyan/zero assignments store [2] before [1]. */
    color[0] = 0.0f;
    color[1] = color[2] = 1.0f;

    /* Single colored segments. */
    if (colorIndex == RAIL_COLOR_CYAN) {
        color[0] = 0.0f;
        color[1] = color[2] = 1.0f;
        CG_RailTrail2(color, start, end);
        return;
    }
    if (colorIndex == RAIL_COLOR_RED) {
        color[0] = 1.0f;
        color[1] = 0.0f;
        color[2] = 0.0f;
        CG_RailTrail2(color, start, end);
        return;
    }
    if (colorIndex == RAIL_COLOR_YELLOW) {
        color[0] = 1.0f;
        color[1] = 1.0f;
        color[2] = 0.0f;
        CG_RailTrail2(color, start, end);
        return;
    }
    if (colorIndex == RAIL_COLOR_GREEN) {
        color[0] = 0.0f;
        color[1] = 1.0f;
        color[2] = 0.0f;
        CG_RailTrail2(color, start, end);
        return;
    }
    if (colorIndex == RAIL_COLOR_BLUE) {
        color[0] = 0.0f;
        color[1] = 0.0f;
        color[2] = 1.0f;
        CG_RailTrail2(color, start, end);
        return;
    }
    if (colorIndex == RAIL_COLOR_WHITE) {
        color[0] = 1.0f;
        color[1] = 1.0f;
        color[2] = 1.0f;
        CG_RailTrail2(color, start, end);
        return;
    }

    if (colorIndex == RAIL_BOX_CYAN) {
    } else if (colorIndex == RAIL_BOX_RED) {
        color[0] = 1.0f;
        color[1] = color[2] = 0.0f;
    } else if (colorIndex == RAIL_RING) {
        /* A horizontal ring of radius start[0] around end. */
        radius = start[0];
        axis[0] = 0.0f;
        axis[1] = 0.0f;
        axis[2] = 1.0f;
        PerpendicularVector(radial, axis);
        CrossProduct(axis, radial, tangent);
        /* Same ring construction as CG_DebugCircleEx / game G_DebugCircleEx:
         * block-scoped sine/cosine and two VectorMA-style passes. */
        for (i = 0; i < sizeof(points) / sizeof(points[0]); i++) {
            float s;
            float c;
            float angle = (float)i;
            angle *= 0.3926991f;

            BG_SinCos(angle, &s, &c);
            s *= radius;
            c *= radius;

            points[i][0] = end[0] + tangent[0] * s;
            points[i][1] = end[1] + tangent[1] * s;
            points[i][2] = end[2] + tangent[2] * s;
            points[i][0] += radial[0] * c;
            points[i][1] += radial[1] * c;
            points[i][2] += radial[2] * c;
        }
        for (i = 0; i < sizeof(points) / sizeof(points[0]); i++) {
            CG_RailTrail2(color, points[i], points[(i + 1) & (RAIL_RING_SEGMENTS - 1)]);
        }
        return;
    }

    /* The twelve edges of the box spanned by the two corners. */
    diff[0] = start[0] - end[0];
    diff[1] = start[1] - end[1];
    diff[2] = start[2] - end[2];
    VectorCopy(start, v1);
    VectorCopy(start, v2);
    VectorCopy(start, v3);
    v1[0] -= diff[0];
    v2[1] -= diff[1];
    v3[2] -= diff[2];
    CG_RailTrail2(color, start, v1);
    CG_RailTrail2(color, start, v2);
    CG_RailTrail2(color, start, v3);
    VectorCopy(end, v4);
    VectorCopy(end, v5);
    VectorCopy(end, v6);
    v4[0] += diff[0];
    v5[1] += diff[1];
    v6[2] += diff[2];
    CG_RailTrail2(color, end, v4);
    CG_RailTrail2(color, end, v5);
    CG_RailTrail2(color, end, v6);
    CG_RailTrail2(color, v2, v6);
    CG_RailTrail2(color, v6, v1);
    CG_RailTrail2(color, v1, v5);
    CG_RailTrail2(color, v2, v4);
    CG_RailTrail2(color, v4, v3);
    CG_RailTrail2(color, v3, v5);
}
