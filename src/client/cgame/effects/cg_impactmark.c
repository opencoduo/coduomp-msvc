// Source: uo_cgame_mp_x86.dll 0x3002e520..0x3002e8ba
//
// CG_ImpactMark — project a decal (bullet hole / blast scorch) onto world
// surfaces at `origin` along the surface direction `dir`, then either draw it as
// a temporary poly this frame or persist it as a mark for CG_AddMarks to age out.
// It is REJECTED: this body
// is the cgame mark/decal projector — it gates on cg_addMarks, uses
// VectorNormalize2 / PerpendicularVector / RotatePointAroundVector to build a
// decal quad, clips it via trap_R_MarkFragments, packs an RGBA color per vertex,
// and emits the result via trap_R_AddPolyToScene or CG_AllocMark. No player-unlink
// behavior is present.
//
// i386 ABI notes: `dir` arrives in ECX; the other parameters are stack
// arguments. The 0x9264-byte frame is probed with _chkstk and carries a /GS
// cookie. The final two parameters are (temporary, duration): the duration
// slot defaults to 20000 and is stored to mark->duration.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <string.h>

#define MAX_MARK_FRAGMENTS 384
#define MAX_MARK_POINTS 1024
#define CG_MARK_ORIGINAL_POINTS 4
#define CG_MARK_DEFAULT_DURATION 20000

void CG_ImpactMark(qhandle_t markShader, const vec3_t origin, const vec3_t dir, float orientation, float red,
                   float green, float blue, float alpha, qboolean alphaFade, float radius, qboolean temporary,
                   int32_t duration)
{
    vec3_t axis[3];
    vec3_t originalPoints[CG_MARK_ORIGINAL_POINTS];
    uint8_t colors[4];
    int i, j;
    int numFragments;
    markFragment_t markFragments[MAX_MARK_FRAGMENTS], *mf;
    polyVert_t markPoints[MAX_MARK_POINTS];
    polyVert_t *v;
    markPoly_t *mark;

    if (!cg_marks.integer) {
        return;
    }
    if (cg.suppressMarksGate) {
        return;
    }
    if (duration < 0) {
        duration = CG_MARK_DEFAULT_DURATION;
    }

    // create the texture axis
    VectorNormalize2(dir, axis[0]);
    PerpendicularVector(axis[1], axis[0]);
    RotatePointAroundVector(axis[2], axis[0], axis[1], orientation);
    CrossProduct(axis[0], axis[2], axis[1]);

    // create the full polygon
    for (i = 0; i < 3; i++) {
        originalPoints[0][i] = origin[i] - radius * axis[1][i] - radius * axis[2][i];
        originalPoints[1][i] = origin[i] + radius * axis[1][i] - radius * axis[2][i];
        originalPoints[2][i] = origin[i] + radius * axis[1][i] + radius * axis[2][i];
        originalPoints[3][i] = origin[i] - radius * axis[1][i] + radius * axis[2][i];
    }

    numFragments = trap_R_MarkFragments(CG_MARK_ORIGINAL_POINTS, originalPoints, origin, axis, radius, MAX_MARK_POINTS, markPoints, MAX_MARK_FRAGMENTS, markFragments, markShader);

    colors[0] = red * 255;
    colors[1] = green * 255;
    colors[2] = blue * 255;
    colors[3] = alpha * 255;

    // add the fragments
    for (i = 0, mf = markFragments; i < numFragments; i++, mf++) {
        // we have an upper limit on the complexity of polygons
        // that we store persistantly
        if (mf->numPoints > MARK_FRAGMENT_MAX_POINTS) {
            mf->numPoints = MARK_FRAGMENT_MAX_POINTS;
        }
        v = &markPoints[mf->firstPoint];
        for (j = 0; j < mf->numPoints; j++) {
            *(int *)v[j].modulate = *(int *)colors;
        }

        // if it is a temporary (shadow) mark, add it immediately and forget about it
        if (temporary) {
            trap_R_AddPolyToScene(mf->shaderHandle, mf->numPoints, v);
            continue;
        }

        // otherwise save it persistantly
        mark = CG_AllocMark();
        mark->markTime = cg.time;
        mark->alphaFade = alphaFade;
        mark->markShader = mf->shaderHandle;
        mark->numVerts = mf->numPoints;
        mark->colors[0] = red;
        mark->colors[1] = green;
        mark->colors[2] = blue;
        mark->colors[3] = alpha;
        mark->duration = duration;
        memcpy(mark->verts, &markPoints[mf->firstPoint], mf->numPoints * sizeof(markPoints[0]));
    }
}
