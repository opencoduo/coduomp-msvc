// Source: uo_cgame_mp_x86.dll 0x300272b0..0x3002783f
//
// CG_AddFlameToScene (0x300272b0) — draw one flame's chunk chain (RTCW
// CG_AddFlameSpriteToScene shape). Walks the parent-linked chain from fHead, frees
// dead successors, raises the owner's blow-sound envelope while the flame is
// swung, merges close young chunks, skips chunks that would overdraw the last
// drawn one, and adds the rest through CG_AddFlameSpriteToScene.
//
// ABI: LTCG passes fHead in EAX.
// Machine-code facts:
//   - The unit is compiled with /Op: float assignments, int-to-double
//     conversions and the inlined VectorDistance results are stored and
//     reloaded.
//   - The young-chunk test compares the double age against the birth time;
//     the merge gate compares a binary32 copy of the age.

#include "reference_client_crt.h"
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "math/vector_macros.h"

#include <math.h>
#include <stdlib.h>

/* Under /Op these select the x87 intrinsic forms (_CIpow, FABS). */
#pragma intrinsic(pow, fabs)

#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])

#define FLAME_SOUND_RANGE 1024.0f
#define FLAME_BLOW_VOLUME_SCALE 500.0f
#define FLAME_MERGE_SIZE 72.5f
#define FLAME_MERGE_TIME 50.0
#define FLAME_OVERDRAW_SIZE 30.0f

void CG_AddFlameToScene(flameChunk_t *fHead)
{
    flameChunk_t *f, *fNext;
    flameChunk_t *lastBlowChunk = NULL;
    flameChunk_t *lastDrawnChunk = NULL;
    qboolean ownerFiring;
    qboolean isClientFlame;
    qboolean firing;
    double headTimeStart;
    double lived;
    float vdist;
    float dot;
    float sizeScale;
    float mergeScale;
    float drawnDist;
    float viewDist;
    float sizeFrac;
    float sizeCap;
    float timeDiff;
    float alpha;
    vec3_t toView;
    vec3_t toChunk;

    CG_UpdateFlameTime();

    f = fHead;
    if (f == cg_flameInfo[f->ownerInfoIndex].ownerChunk && cg_flameInfo[f->ownerInfoIndex].clientFrame >= cg.clientFrame) {
        ownerFiring = qtrue;
    } else {
        ownerFiring = qfalse;
    }
    isClientFlame = (f->ownerInfoIndex == cg.snap->ps.psClientNum);

    if (ownerFiring) {
        headTimeStart = fHead->spawnTime;
        firing = qtrue;
    } else {
        headTimeStart = cg_flameTime;
        firing = qfalse;
    }

    while (f) {
        if (f->parent && f->parent->listMarker) {
            // kill it
            CG_FreeFlameChunk(f->parent);
            f->parent = NULL;
        }
        fNext = f->parent;

        lived = headTimeStart - f->spawnTime;

        // update the "blow" sound volume (louder as we sway it)
        {
            /* retail stores and reloads the sqrt result before vdist (0x300273ce) */
            volatile float distance = VectorDistance(cg.refdef.vieworg, f->worldPos);
            vdist = distance;
        }
        if (f->birthTime > lived && lastBlowChunk) {
            if (cg_flameSoundLoops[f->ownerInfoIndex].envA < 1.0f) {
                dot = DotProduct(f->axisDir, lastBlowChunk->axisDir);
                if (dot < 1.0f && vdist < FLAME_SOUND_RANGE) {
                    cg_flameSoundLoops[f->ownerInfoIndex].envA +=
                        (1.0f - vdist / FLAME_SOUND_RANGE) * (1.0f - dot) * FLAME_BLOW_VOLUME_SCALE;
                    if (cg_flameSoundLoops[f->ownerInfoIndex].envA > 1.0f) {
                        cg_flameSoundLoops[f->ownerInfoIndex].envA = 1.0f;
                    }
                }
            }
        }
        lastBlowChunk = f;

        if (!f->deadFlag && f->birthTime * 0.2f < (float)lived) {
            // merge young chunks that have drifted together
            while (fNext && !f->kind && !fNext->kind) {
                sizeScale = __min(f->radius / FLAME_MERGE_SIZE, 1.0f);
                mergeScale = isClientFlame ? 0.1f : 0.25f;
                if (!(VectorDistance(f->worldPos, fNext->worldPos)
                      < pow((sizeScale + 1.0f) * 0.5f, 1.5) * f->radius * mergeScale * 2)) {
                    break;
                }
                timeDiff = f->spawnTime - fNext->spawnTime;
                if (!(fabs(timeDiff) < FLAME_MERGE_TIME)) {
                    break;
                }
                CG_MergeFlameChunks(f, fNext);
                fNext = f->parent;
            }

            // skip a chunk that would only overdraw the last drawn chunk
            if (!(ownerFiring && isClientFlame) && firing && lastDrawnChunk
                && fabs(lastDrawnChunk->radius - f->radius) < f->radius / 10.0f) {
                VectorSubtract(cg.refdef.vieworg, lastDrawnChunk->worldPos, toView);
                VectorSubtract(f->worldPos, lastDrawnChunk->worldPos, toChunk);
                drawnDist = VectorNormalize(toChunk);
                viewDist = VectorNormalize(toView);
                sizeCap = __min(f->radius, FLAME_OVERDRAW_SIZE);
                sizeFrac = __min(f->radius / FLAME_OVERDRAW_SIZE, 1.0f);
                if (((1.0 - fabs(DotProduct(toChunk, toView))) * 0.9f + 0.1f) * (viewDist / sizeCap * drawnDist)
                    < pow(1.0 - f->lifeFraction, 3.0) * sizeFrac * 32.0) {
                    goto skipDraw;
                }
            }

            if (f->lifeFraction < 0.5f) {
                alpha = f->lifeFraction / 0.5f;
            } else if (f->lifeFraction > 0.5f) {
                alpha = 1.0f - (f->lifeFraction - 0.5f) / 0.5f;
            } else {
                alpha = 1.0f;
            }
            CG_AddFlameSpriteToScene(f, f->lifeFraction, alpha * 0.5f, 1);
            lastDrawnChunk = f;

skipDraw:
            f->sizeRate = CG_FlameGetSizeRate(f);
        }

        f = fNext;
    }
}
