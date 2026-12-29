// Source: uo_cgame_mp_x86.dll 0x30024050..0x30025561
//
// CG_FireFlameChunks: RTCW cg_flamethrower.c CG_AddFlameChunks. While an
// owner keeps firing, spawns chunks along the path between the previous and the
// current frame's nozzle state (cg_flameInfo[owner]), otherwise spawns one chunk;
// then stores the current state back into cg_flameInfo[owner].
//
// Retail facts kept by this source:
// - The water test reads `thisOrg` before it is computed (original bug).
// - The terminal chunk's roll seed is 0.0 / timescale (original bug).
// - VectorLength (Q3 q_shared.h) is inlined at every retail call and has no
//   standalone retail body; this file-static copy keeps one (calling
//   q_math.c _VectorLength instead grows the body by 160 bytes). CG_FlameLerpVec
//   (RTCW) keeps its retail body 0x30023b20.
// - fabs/pow results are float-typed as the period C++ float overloads give;
//   this /TC unit spells them as (float) conversions.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "math/vector_macros.h"

#include <math.h>
#include <stdlib.h>

#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))
#define random() (rand() / 32768.0f)

/* Evaluates x up to three times, like the windef max/min macros. */
#define FLAME_CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : (x) > (hi) ? (hi) : (x))

/* The size target occupies the dual-role dword at +0x5c. */
#define CG_FLAME_SIZE_MAX(f) (*(float *)&(f)->startSpeedBits)

#define FLAME_LIFETIME 1666.0f
#define FLAME_CHUNK_KIND_STREAM 0
#define FLAME_CHUNK_KIND_FIRST 1

void CG_FireFlameChunks(vec3_t angles, centity_t *cent, vec3_t origin, float speedScale, int32_t firing,
                              int32_t flags)
{
    cgFlameInfo_t *centInfo;
    flameChunk_t *f, *of;
    vec3_t thisAngles, lastAngles, lastDir, dir;
    vec3_t thisFwd, thisRight, thisUp;
    vec3_t lastFwd, lastRight, lastUp;
    vec3_t fwd, right, up;
    vec3_t thisOrg, lastOrg, org, endOrg;
    vec3_t vec, intVel, lastVel, vel;
    trace_t trace;
    /* Dead initializers: they give retail's loop-tail ft hold, frame order and lifetime add pair. */
    double ft = 0;
    double timeInc, fracInc, backLerp, span;
    float frameTime, rate, sizeScale;
    int t;
    int lifetime = 0;
    /* Lifetime / 10 is a named local; c2 then adds t last in the scatter index (0x30024c6f). */
    int tenth = 0;
    qboolean firstPerson, blocked, doLerp;

    firstPerson = (cent->currentState.number == cg.snap->ps.psClientNum && !cg.renderingThirdPerson);
    centInfo = &cg_flameInfo[cent->currentState.number];
    blocked = qfalse;

    if (speedScale <= 0.01f) {
        return;
    }
    if (CG_PointContents(thisOrg, cent->currentState.number, CONTENTS_WATER)) {
        return;
    }
    if (!firing) {
        return;
    }

    CG_UpdateFlameTime();

    frameTime = cg.frametime;
    rate = (float)fabs(AngleNormalize180(angles[1] - centInfo->prevDir[1])) / (__max(frameTime, 0.0001f) * 0.001f);
    rate = __max(rate, (float)fabs(AngleNormalize180(angles[0] - centInfo->prevDir[0])) / (__max(frameTime, 0.0001f) * 0.001f));
    rate = __min(rate, 200.0f);

    VectorCopy(angles, thisAngles);
    VectorCopy(centInfo->emitDir, lastDir);
    AngleVectors(thisAngles, thisFwd, thisRight, thisUp);
    VectorCopy(origin, thisOrg);
    /* thisUp, thisFwd and intVel are read through block pointer locals so their
     * elements number late; with tenth this gives retail's from-first lerp lanes for
     * vel, fwd and up (0x3002488b, 0x30024989, 0x30024a85). */
    {
        const float *upPtr = thisUp;

        VectorMA(thisOrg, 4, upPtr, thisOrg);
    }
    {
        const float *fwdPtr = thisFwd;

        VectorMA(thisOrg, 4, fwdPtr, thisOrg);
    }
    VectorCopy(thisOrg, endOrg);

    {
        float *const iv = intVel;

        VectorClear(iv);
        doLerp = qfalse;
        if (cent->currentState.number == cg.snap->ps.psClientNum) {
            if (centInfo->clientFrame >= cg.clientFrame - 1) {
                doLerp = qtrue;
            }
        } else if (centInfo->clientFrame >= cg.clientFrame - 1 || centInfo->lastEmitTime >= cg_flameTime - 150) {
            doLerp = qtrue;
        }

        if (cent->currentState.number == cg.snap->ps.psClientNum && VectorLength(cg.snap->ps.velocity) > 1.0f) {
            VectorScale(cg.snap->ps.velocity, 0.75f, iv);
        } else if (doLerp) {
            VectorSubtract(thisOrg, centInfo->prevEmitOrigin, vec);
            VectorScale(vec, 1000.0f / (float)__max(cg_flameTime - centInfo->lastEmitTime, 20.0), iv);
        }
        VectorScale(iv, 0.5f, iv);
    }

    sizeScale = (speedScale + 1.0f) * 0.5f;
    lifetime = sizeScale * FLAME_LIFETIME;

    VectorSet(org, cent->lerpOrigin[0], cent->lerpOrigin[1], cg.refdef.vieworg[2]);
    CG_Trace(&trace, org, cg_flameTraceMins, cg_flameTraceMaxs, endOrg, cent->currentState.number, MASK_PLAYERSOLID);
    if (trace.fraction < 1.0f || trace.startsolid) {
        blocked = qtrue;
        lifetime = lifetime * 0.5f;
        VectorCopy(trace.endpos, endOrg);
    }

    if (doLerp && centInfo->ownerChunk && centInfo->soundPathFlag == firing) {
        centInfo->emitAccumTime += cg.frametime;
        if (speedScale > 1.0f) {
            speedScale = (float)pow((Q_SwayRand(0.334234f, 0.1978653f, cg_flameTime) + 1.0f) * 0.5f, 0.5) * 0.0f + 1.0f;
        }

        VectorCopy(centInfo->prevDir, lastAngles);
        AngleVectors(lastAngles, lastFwd, lastRight, lastUp);
        VectorCopy(centInfo->prevEmitOrigin, lastOrg);
        of = centInfo->ownerChunk;
        VectorCopy(centInfo->prevSpawnVel, lastVel);
        centInfo->soundPathFlag = firing;

        timeInc = 1000.0 * ((firstPerson ? 0.75 : 0.35) * 16.0 / 900.0);
        if (!firstPerson) {
            float dist = VectorDistance(cg.refdef.vieworg, thisOrg);
            timeInc *= FLAME_CLAMP(dist, 2048.0f, 6000.0f) / 2048.0f;
        } else {
            timeInc *= 1.0f - FLAME_CLAMP(__max(rate - 30.0f, 0.0f) * 0.0025f, 0.0f, 0.8f);
        }
        /* Ft holds the spawn time through the clamp, so of->spawnTime is
         * loaded once (0x30024785). with CG_FlameLerpVec's named factor
         * the driftDir lanes (0x30024d1a) need no extra node on the clamped
         * timeInc store. */
        ft = of->spawnTime;
        if ((cg_flameTime - ft) / timeInc > 180.0) {
            timeInc = (cg_flameTime - ft) / 180.0;
        }

        ft += timeInc;
        t = floor(ft);
        fracInc = timeInc / (cg_flameTime - of->spawnTime);
        backLerp = 1.0 - fracInc;
        while (ft <= cg_flameTime) {
            CG_FlameLerpVec(lastOrg, endOrg, backLerp, org);
            /* intVel reaches the vel lerp and both VectorLength(intVel) copies through
             * block pointer locals; with all three, the inlined length sums x, y, z as
             * retail (0x30025089). Any one or two alone leave y, x, z or worse. */
            {
                const float *ivl = intVel;

                CG_FlameLerpVec(lastVel, ivl, backLerp, vel);
            }
            CG_FlameLerpVec(lastDir, thisAngles, backLerp, dir);

            f = CG_SpawnFlameChunk(of);
            if (!f) {
                CG_Printf("Out of flame chunks\n");
                return;
            }
            f->emitArgFlag = flags;
            f->kind = FLAME_CHUNK_KIND_STREAM;
            f->emitCounter = centInfo->emitCounter;

            CG_FlameLerpVec(lastFwd, thisFwd, backLerp, fwd);
            VectorNormalize(fwd);
            CG_FlameLerpVec(lastRight, thisRight, backLerp, right);
            VectorNormalize(right);
            CG_FlameLerpVec(lastUp, thisUp, backLerp, up);
            VectorNormalize(up);

            f->smokeDensityRate = ((float)pow(random(), 1.0) * 0.5f + (Q_SwayRand(4.723876f, 6.52244f, ft) * 0.5f + 1.0f) * 0.25f
                                   + (Q_SwayRand(10.45376f, 11.47652f, ft) + 1.0f) * 0.125f) * (speedScale * 0.75f + 0.35f) * 140.0f;
            if (f->smokeDensityRate > 110.0f) {
                f->smokeDensityRate = 110.0f;
            }
            CG_FLAME_SIZE_MAX(f) = (speedScale * 0.75f + 0.25f) * (140.0f - f->smokeDensityRate);
            f->startSpeed = f->radius = (1.0f - (firstPerson ? 0.9f : 0.6f) * f->smokeDensityRate / 140.0f) * 16.0f;
            f->expansionRate = 60.0f;
            f->birthTime = 0;
            f->ownerSentinel = 1;
            centInfo->emitRandSeed = t;

            if (firstPerson && (centInfo->emitSeedGate > t || centInfo->emitSeedGate < t - 200)) {
                tenth = lifetime / 10;
                f->emitScatterIndex = t + rand() % (lifetime - lifetime / 4 - tenth) + tenth;
                centInfo->emitSeedGate = t;
            }

            f->spawnTime = ft;
            f->endTime = lifetime + ft;
            f->sizeRate = speedScale * CG_FLAME_SIZE_MAX(f) / FLAME_LIFETIME;
            if (blocked) {
                f->driftSpeed = 0;
            } else {
                f->driftSpeed = (speedScale * 0.9f + 0.1f) * 900.0f;
            }
            VectorCopy(fwd, f->driftDir);
            VectorCopy(fwd, f->axisDir);
            f->soundAmpRate = speedScale;
            VectorNormalize(f->driftDir);
            VectorScale(f->driftDir, f->driftSpeed, f->driftDir);
            VectorAdd(f->driftDir, vel, f->driftDir);
            VectorNormalize(f->driftDir);

            f->spawnTimeCopy = ft;
            VectorCopy(org, f->localPos);
            f->driftStartTime = ft;
            VectorCopy(f->localPos, f->posCopy);
            f->endTimeCopy = f->driftStartTime;
            f->alpha = 1.0f;

            if (firstPerson) {
                f->lifeRate = 0.35 * (1.0 / FLAME_CLAMP(0.25 * __min(rate, 400.0f),
                                                       (1.0f - __min(centInfo->emitAccumTime, 1000) * 0.001f) * 0.25f + 0.75f, 20.0));
                f->lifeRate = FLAME_CLAMP(f->lifeRate, 0.06, 100.0);
                span = f->endTime - f->spawnTime;
                f->lifeStartTime = (random() * span) * f->lifeRate + f->spawnTime;
                if (cent->currentState.number < MAX_CLIENTS) {
                    {
                        const float *ivl = intVel;

                        f->lifeStartTime += FLAME_CLAMP(VectorLength(ivl) * 0.0005f, 0.0f, 0.07f) * span;
                    }
                }
            } else {
                f->lifeRate = 0.35 * (1.0 / FLAME_CLAMP(0.125 * __min(rate, 100.0f),
                                                       (1.0f - __min(centInfo->emitAccumTime, 1000) * 0.001f) * 0.25f + 0.75f, 20.0));
                f->lifeRate = FLAME_CLAMP(f->lifeRate, 0.04, 100.0);
                span = f->endTime - f->spawnTime;
                f->lifeStartTime = (random() * span) * f->lifeRate + f->spawnTime;
                if (cent->currentState.number < MAX_CLIENTS) {
                    {
                        const float *ivl = intVel;

                        f->lifeStartTime += FLAME_CLAMP(VectorLength(ivl) * 0.0005f, 0.0f, 0.07f) * span;
                    }
                }
            }

            centInfo->lastFlameTime = cg_flameTime;
            f->ownerClientNum = f->ownerInfoIndex = cent->currentState.number;
            f->centFlags = cent->currentState.weapon;
            f->radiusBaseA = random() * 360.0f;
            /* The parenthesised conversion is an op269 node (no code); it
             * schedules the 360 multiply before the floor argument setup as
             * retail (0x3002516e). */
            f->radiusBaseB = (((float)rand()) / 32768.0f) * 360.0f;
            f->deadFlag = 0;
            f->endTimeCopy2 = ft;
            f->endTimeCopy3 = ft;
            ft += timeInc;
            VectorCopy(dir, f->emitBasis);
            VectorCopy(thisOrg, f->emitOrigin);
            t = floor(ft);
            centInfo->ownerChunk = f;
            of = f;
            backLerp -= fracInc;
        }
    } else {
        centInfo->emitAccumTime = 0;
        CG_PlaySoundAliasByName(cent->currentState.number, thisOrg, cgs.media.flameStartSound);
        centInfo->emitCounter++;
        centInfo->soundPathFlag = firing;
        VectorCopy(endOrg, org);

        f = CG_SpawnFlameChunk(NULL);
        if (!f) {
            CG_Printf("Out of flame chunks\n");
            return;
        }
        f->emitArgFlag = flags;
        f->kind = FLAME_CHUNK_KIND_FIRST;
        f->emitCounter = centInfo->emitCounter;
        f->spawnTime = cg_flameTime;
        f->endTime = cg_flameTime + lifetime;
        f->startSpeed = f->radius = (f->smokeDensityRate * (0.9f / 140.0f) + 0.9f) * 16.0f;
        f->smokeDensityRate = 0;
        CG_FLAME_SIZE_MAX(f) = sizeScale * 140.0f;
        f->sizeRate = CG_FLAME_SIZE_MAX(f) * speedScale / FLAME_LIFETIME;
        f->spawnTimeCopy = cg_flameTime;
        VectorCopy(org, f->localPos);
        f->driftStartTime = cg_flameTime;
        if (blocked) {
            f->driftSpeed = 0;
        } else {
            f->driftSpeed = (speedScale * 0.7f + 0.3f) * 900.0f;
        }
        {
            const float *fwdPtr = thisFwd;

            VectorCopy(fwdPtr, f->driftDir);
            VectorCopy(fwdPtr, f->axisDir);
        }
        f->soundAmpRate = speedScale;
        VectorNormalize(f->driftDir);
        VectorScale(f->driftDir, f->driftSpeed, f->driftDir);
        {
            const float *iv = intVel;

            VectorAdd(f->driftDir, iv, f->driftDir);
        }
        VectorNormalize(f->driftDir);
        VectorCopy(f->localPos, f->posCopy);
        f->endTimeCopy = f->driftStartTime;
        f->ownerClientNum = f->ownerInfoIndex = cent->currentState.number;
        f->centFlags = cent->currentState.weapon;
        f->radiusBaseA = (int)(0.0 / cg_timescale.value) % 360;
        /* As in the loop arm; the 360 multiply now precedes the
         * emitBasis stores as retail (0x30025480). */
        f->radiusBaseB = (((float)rand()) / 32768.0f) * 360.0f;
        f->soundAmpRate = speedScale;
        f->deadFlag = 0;
        f->alpha = 1.0f;
        VectorCopy(thisAngles, f->emitBasis);
        f->endTimeCopy3 = f->endTimeCopy2 = cg_flameTime;
        VectorCopy(org, f->emitOrigin);
        f->lifeStartTime = -1.0;
        centInfo->ownerChunk = f;
    }

    centInfo->activeFlag = firing;
    VectorCopy(thisAngles, centInfo->prevDir);
    VectorCopy(thisOrg, centInfo->prevEmitOrigin);
    {
        const float *iv = intVel;

        VectorCopy(iv, centInfo->prevSpawnVelA);
        VectorCopy(iv, centInfo->prevSpawnVel);
    }
    VectorCopy(thisAngles, centInfo->emitDir);
    centInfo->clientFrame = cg.clientFrame;
    centInfo->lastEmitTime = cg_flameTime;
}
