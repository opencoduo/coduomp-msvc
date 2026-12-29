#include "collision_brush_traces.h"
#include "collision_map_load.h"



/*
 * Complete sight-segment brush clipping primitive:
 *
 *   CoDUOMP.exe  0x00428ae0..0x00428ffc
 *   coduo_lnxded 0x0805b67d..0x0805bdac
 *
 * The interval decisions and one-based brush result agree.  Windows retains
 * selected end distances and quotient comparisons at PC=53; Linux stores the
 * corresponding values as binary32 under PC=64.
 *
 * Every dot product is the Quake 3 DotProduct macro form (coduo_lnxded
 * 0x0805bc62): MSVC orders a later chain's terms from the shapes of
 * earlier ones in the function, so a hand-reordered capsule dot moved the
 * mins/maxs d1 terms (retail x, z, y at 0x00428ef8).
 */

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])

int CM_SightTraceThroughBrush(const traceWork_t *tw, const collisionBrush_t *brush)
{
    int i;
    const cplane_t *plane;
    float dist;
    float leaveFrac;
    float enterFrac;
    float d1;
    float d2;
    float f;
    float sign;
    const float *bounds;
    qboolean maxsPass;
    const collisionBrushSide_t *side;
    int sideCount;
    float t;
    vec3_t startp;
    vec3_t endp;

    enterFrac = 0;
    leaveFrac = 1;
    sign = -1;
    bounds = brush->mins;
    maxsPass = qfalse;

    if (tw->sphere.use) {
        for (;;) {
            for (i = 0; i < 3; i++) {
                d1 = (tw->start[i] - bounds[i]) * sign - tw->sphereExtents[i];
                d2 = (tw->end[i] - bounds[i]) * sign - tw->sphereExtents[i];

                if (d1 > 0) {
                    f = d1 - d2;
                    if (d2 > 0) {
                        return 0;
                    }
                    if (f * enterFrac < d1) {
                        enterFrac = d1 / f;
                        if (enterFrac >= leaveFrac) {
                            return 0;
                        }
                    }
                } else if (d2 > 0) {
                    f = d1 - d2;
                    if (leaveFrac * f < d1) {
                        leaveFrac = d1 / f;
                        if (enterFrac >= leaveFrac) {
                            return 0;
                        }
                    }
                }
            }

            if (maxsPass) {
                break;
            }
            sign = 1;
            bounds = brush->maxs;
            maxsPass = qtrue;
        }

        sideCount = brush->nonAxialSideCount;
        side = brush->nonAxialSides;
        while (sideCount) {
            plane = side->plane;

            // adjust the plane distance apropriately for radius
            dist = plane->dist + tw->sphere.radius;
            // find the closest point on the capsule to the plane
            t = DotProduct(plane->normal, tw->sphere.offset);
            if (t > 0) {
                VectorSubtract(tw->start, tw->sphere.offset, startp);
                VectorSubtract(tw->end, tw->sphere.offset, endp);
            } else {
                VectorAdd(tw->start, tw->sphere.offset, startp);
                VectorAdd(tw->end, tw->sphere.offset, endp);
            }
            d1 = DotProduct(startp, plane->normal) - dist;
            d2 = DotProduct(endp, plane->normal) - dist;

            if (d1 > 0) {
                f = d1 - d2;
                if (d2 > 0) {
                    return 0;
                }
                if (f * enterFrac < d1) {
                    enterFrac = d1 / f;
                    if (enterFrac >= leaveFrac) {
                        return 0;
                    }
                }
            } else if (d2 > 0) {
                f = d1 - d2;
                if (leaveFrac * f < d1) {
                    leaveFrac = d1 / f;
                    if (enterFrac >= leaveFrac) {
                        return 0;
                    }
                }
            }

            sideCount--;
            side++;
        }
    } else {
        for (;;) {
            for (i = 0; i < 3; i++) {
                d1 = (tw->start[i] - bounds[i]) * sign - tw->maxs[i];
                d2 = (tw->end[i] - bounds[i]) * sign - tw->maxs[i];

                if (d1 > 0) {
                    f = d1 - d2;
                    if (d2 > 0) {
                        return 0;
                    }
                    if (f * enterFrac < d1) {
                        enterFrac = d1 / f;
                        if (enterFrac >= leaveFrac) {
                            return 0;
                        }
                    }
                } else if (d2 > 0) {
                    f = d1 - d2;
                    if (leaveFrac * f < d1) {
                        leaveFrac = d1 / f;
                        if (enterFrac >= leaveFrac) {
                            return 0;
                        }
                    }
                }
            }

            if (maxsPass) {
                break;
            }
            sign = 1;
            bounds = brush->maxs;
            maxsPass = qtrue;
        }

        sideCount = brush->nonAxialSideCount;
        side = brush->nonAxialSides;
        while (sideCount) {
            plane = side->plane;

            // adjust the plane distance apropriately for mins/maxs
            dist = plane->dist - DotProduct(tw->offsets[plane->signbits], plane->normal);

            d1 = DotProduct(tw->start, plane->normal) - dist;
            d2 = DotProduct(tw->end, plane->normal) - dist;

            if (d1 > 0) {
                f = d1 - d2;
                if (d2 > 0) {
                    return 0;
                }
                if (f * enterFrac < d1) {
                    enterFrac = d1 / f;
                    if (enterFrac >= leaveFrac) {
                        return 0;
                    }
                }
            } else if (d2 > 0) {
                f = d1 - d2;
                if (leaveFrac * f < d1) {
                    leaveFrac = d1 / f;
                    if (enterFrac >= leaveFrac) {
                        return 0;
                    }
                }
            }

            sideCount--;
            side++;
        }
    }

    return brush - cm.brushes + 1;
}
