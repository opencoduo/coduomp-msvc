#include "collision_brush_traces.h"
#include "collision_map_load.h"




/*
 * Complete swept-volume brush clipping primitive:
 *
 *   CoDUOMP.exe  0x00426a80..0x0042721b
 *   coduo_lnxded 0x08058f0a..0x08059874
 *
 * Both bodies clip the same enter/leave interval and select the same side.
 * Windows retains selected end distances and quotient comparisons at PC=53;
 * Linux stores those intermediates as binary32 under PC=64.  Like
 * CM_SightTraceThroughBrush, retail tests sphere.use once (0x00426ac7) and
 * runs separate axial and side loops for each volume kind.  The unit is /GS
 * (cookie at 0x00426a83).
 *
 * coduo_lnxded keeps d1 - SURFACE_CLIP_EPSILON in its own local
 * (0x0805902e) and writes every dot product in the Quake 3 macro form; the
 * frac local is what lets MSVC give retail's side-loop dot orders.
 */

#define SURFACE_CLIP_EPSILON 0.125f
#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])

void CM_TraceThroughBrush(traceWork_t *tw, const collisionBrush_t *brush)
{
    int i;
    const cplane_t *plane;
    float dist;
    float enterFrac;
    float leaveFrac;
    float d1;
    float d2;
    float f;
    qboolean allsolid;
    float sign;
    const collisionBrushSide_t *leadside;
    const float *bounds;
    qboolean maxsPass;
    const collisionBrushSide_t *side;
    int sideCount;
    float t;
    float frac;
    collisionBrushSide_t axialSide;
    vec3_t startp;
    vec3_t endp;
    cplane_t axialPlane;

    enterFrac = 0;
    leaveFrac = tw->trace.fraction;
    allsolid = qtrue;
    leadside = NULL;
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
                        if (f <= 0) {
                            return;
                        }
                        if (d2 >= SURFACE_CLIP_EPSILON) {
                            return;
                        }
                        allsolid = qfalse;
                    }
                    frac = d1 - SURFACE_CLIP_EPSILON;
                    if (frac > enterFrac * f) {
                        enterFrac = frac / f;
                        if (enterFrac >= leaveFrac) {
                            return;
                        }
                    } else if (leadside) {
                        continue;
                    }
                    axialSide.materialIndex = brush->axialMaterialIndices[maxsPass * 3 + i];
                    axialPlane.normal[2] = 0;
                    axialPlane.normal[1] = 0;
                    axialPlane.normal[0] = 0;
                    axialPlane.normal[i] = sign;
                    axialSide.plane = &axialPlane;
                    leadside = &axialSide;
                } else if (d2 > 0) {
                    f = d1 - d2;
                    allsolid = qfalse;
                    if (leaveFrac * f < d1) {
                        leaveFrac = d1 / f;
                        if (enterFrac >= leaveFrac) {
                            return;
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
                    if (f <= 0) {
                        return;
                    }
                    if (d2 >= SURFACE_CLIP_EPSILON) {
                        return;
                    }
                    allsolid = qfalse;
                }
                frac = d1 - SURFACE_CLIP_EPSILON;
                if (frac > enterFrac * f) {
                    enterFrac = frac / f;
                    if (enterFrac >= leaveFrac) {
                        return;
                    }
                    leadside = side;
                } else if (!leadside) {
                    leadside = side;
                }
            } else if (d2 > 0) {
                f = d1 - d2;
                allsolid = qfalse;
                if (leaveFrac * f < d1) {
                    leaveFrac = d1 / f;
                    if (enterFrac >= leaveFrac) {
                        return;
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
                        if (f <= 0) {
                            return;
                        }
                        if (d2 >= SURFACE_CLIP_EPSILON) {
                            return;
                        }
                        allsolid = qfalse;
                    }
                    frac = d1 - SURFACE_CLIP_EPSILON;
                    if (frac > enterFrac * f) {
                        enterFrac = frac / f;
                        if (enterFrac >= leaveFrac) {
                            return;
                        }
                    } else if (leadside) {
                        continue;
                    }
                    axialSide.materialIndex = brush->axialMaterialIndices[maxsPass * 3 + i];
                    axialPlane.normal[2] = 0;
                    axialPlane.normal[1] = 0;
                    axialPlane.normal[0] = 0;
                    axialPlane.normal[i] = sign;
                    axialSide.plane = &axialPlane;
                    leadside = &axialSide;
                } else if (d2 > 0) {
                    f = d1 - d2;
                    allsolid = qfalse;
                    if (leaveFrac * f < d1) {
                        leaveFrac = d1 / f;
                        if (enterFrac >= leaveFrac) {
                            return;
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
                    if (f <= 0) {
                        return;
                    }
                    if (d2 >= SURFACE_CLIP_EPSILON) {
                        return;
                    }
                    allsolid = qfalse;
                }
                frac = d1 - SURFACE_CLIP_EPSILON;
                if (frac > enterFrac * f) {
                    enterFrac = frac / f;
                    if (enterFrac >= leaveFrac) {
                        return;
                    }
                    leadside = side;
                } else if (!leadside) {
                    leadside = side;
                }
            } else if (d2 > 0) {
                f = d1 - d2;
                allsolid = qfalse;
                if (leaveFrac * f < d1) {
                    leaveFrac = d1 / f;
                    if (enterFrac >= leaveFrac) {
                        return;
                    }
                }
            }

            sideCount--;
            side++;
        }
    }

    tw->trace.contents = brush->contents;
    if (!leadside) {
        tw->trace.startsolid = qtrue;
        if (allsolid) {
            tw->trace.allsolid = qtrue;
            tw->trace.fraction = 0;
        }
        return;
    }

    tw->trace.fraction = enterFrac;
    VectorCopy(leadside->plane->normal, tw->trace.normal);
    tw->trace.surfaceFlags = cm.materials[leadside->materialIndex].surfaceFlags;
    tw->trace.material = cm.materials[leadside->materialIndex].shader;
}
