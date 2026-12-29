// Source: uo_cgame_mp_x86.dll 0x30025da0..0x300265bb
//
// CG_MoveFlameChunk (0x30025da0) — per-frame move of one flame chunk (RTCW
// CG_MoveFlame shape). Applies friction through CG_FlameAdjustSpeed (RTCW
// CG_FlameAdjustSpeed), traces a free chunk's extrapolated path against the
// world, reflects it off surfaces, drops a burning drip where it lands, and
// finally recomputes the chunk's world origin.
//
// ABI: cdecl (chunk, time); the chunk lives in EBP. CG_FlameCalcOrg
// takes the chunk in EBX and CG_FlameAdjustSpeed takes it in EAX.
// Machine-code facts:
//   - Not /Op: (double)t is kept in one frame slot, sqrt is the inline FSQRT and
//     float locals stay on the x87 stack.
//   - The owner path reads cg_flameInfo[f->ownerInfoIndex] directly; the drip
//     path re-indexes it after every store.
//   - The landing test compares against cg_flameTraceMaxs[0] (.data), not a
//     literal 2.0f.

#include "reference_client_crt.h"
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>
#include <stdlib.h>

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)
#define VectorLength(v) ((float)sqrt(DotProduct(v, v)))

#define FLAME_FRICTION_PER_SEC 1800.0f
#define FLAME_OWNER_FRICTION_SCALE 0.35f
#define FLAME_OWNER_POS_SCALE 0.05f
#define FLAME_OWNER_DIST_MIN -6.8f
#define FLAME_OWNER_DIST_MAX 30.5
#define FLAME_OWNER_FRICTION_EXP 1.0
#define FLAME_MOVE_THRESHOLD 20
#define FLAME_LOOKAHEAD_TIME 350
#define FLAME_BOUNCE 1.1f
#define FLAME_BOUNCE_SPEED_SCALE 0.25f
#define FLAME_BOUNCE_ALPHA 0.5f
#define FLAME_KIND_SMOKE 5
#define FLAME_SURF_NOIMPACT 0x10
#define FLAME_DRIP_MIN_INTERVAL 200
#define FLAME_DRIP_MAX_INTERVAL 6000.0f
#define FLAME_DRIP_MIN_DIST 32.0f
#define FLAME_DRIP_MAX_SIZE 145.0f
#define FLAME_DRIP_RATE -0.2f
#define FLAME_DRIP_LIFE 2000.0f
#define FLAME_DRIP_SLOPE_LIFE 2000.0
#define FLAME_DRIP_SCATTER_CHANCE 0.3
#define FLAME_DRIP_SCATTER_RANGE 0.45f
#define FLAME_DRIP_SCATTER_MIN 0.25f
#define FLAME_DRIP_LIFE_COUNT 150.0

void CG_MoveFlameChunk(flameChunk_t *f, int t)
{
    vec3_t angles, dir, delta, newOrigin;
    flameChunk_t *owner;
    double elapsed, friction, frac, dist;
    float posDist;
    int i, endTime, lastTime;
    flameChunk_t *drip;

    // subtract friction from speed
    if (f->driftSpeed > 1.0f && f->alpha != 0.0f) {
        elapsed = (t - f->endTimeCopy3) / 1000.0;
        friction = f->alpha * FLAME_FRICTION_PER_SEC;
        owner = cg_flameInfo[f->ownerInfoIndex].ownerChunk;
        if (owner && f->emitCounter == cg_flameInfo[f->ownerInfoIndex].emitCounter
            && cg_flameInfo[f->ownerInfoIndex].clientFrame >= cg.clientFrame - 1) {
            // less friction while the chunk still follows its emitter
            VectorCopy(owner->emitBasis, angles);
            AngleVectors(angles, dir, NULL, NULL);
            VectorSubtract(angles, f->emitBasis, dir);
            for (i = 0; i < 3; i++) {
                dir[i] = AngleNormalize180(dir[i]);
            }
            dist = VectorLength(dir);
            VectorSubtract(f->emitOrigin, owner->emitOrigin, delta);
            posDist = VectorLength(delta) * FLAME_OWNER_POS_SCALE;
            dist = __max(dist, posDist);
            if (dist < FLAME_OWNER_DIST_MAX) {
                if (dist < FLAME_OWNER_DIST_MIN) {
                    frac = 1.0;
                } else {
                    frac = 1.0 - (dist - FLAME_OWNER_DIST_MIN) / (FLAME_OWNER_DIST_MAX - FLAME_OWNER_DIST_MIN);
                }
            } else {
                frac = 0.0;
            }
            friction *= 1.0 - pow(frac, FLAME_OWNER_FRICTION_EXP);
        } else if (!f->kind) {
            friction *= FLAME_OWNER_FRICTION_SCALE;
        }
        CG_FlameAdjustSpeed(f, -(friction * elapsed));
        f->endTimeCopy3 = t;
    }

    if (!f->boneHandle && (f->driftSpeed > 1.0f || f->expansionRate != 0.0f) && t - f->driftStartTime > FLAME_MOVE_THRESHOLD) {
        CG_FlameCalcOrg(f, t, newOrigin);
        if (f->endTimeCopy < t && f->kind != FLAME_KIND_SMOKE) {
            endTime = t + FLAME_LOOKAHEAD_TIME;
            CG_FlameCalcOrg(f, endTime, newOrigin);
            if (VectorDistance(cg_flameDamageTrace.endpos, newOrigin) < cg_flameTraceMaxs[0] && cg_flameDamageTrace.fraction == 1.0f) {
                // the previous trace still covers this path
                VectorCopy(cg_flameDamageTrace.endpos, f->posCopy);
                f->endTimeCopy = endTime;
                CG_FlameCalcOrg(f, t, f->localPos);
                f->driftStartTime = t;
            } else {
                CG_FlamethrowerTrace(&cg_flameDamageTrace, f->posCopy, cg_flameTraceMins, newOrigin, f->ownerInfoIndex, cg_flameTraceMaxs, FLAME_DAMAGE_TRACE_CONTENTMASK);
                if (cg_flameDamageTrace.startsolid) {
                    cg_flameDamageTrace.fraction = 0;
                    VectorCopy(f->posCopy, cg_flameDamageTrace.endpos);
                }
                VectorCopy(cg_flameDamageTrace.endpos, f->posCopy);
                f->endTimeCopy += (endTime - f->endTimeCopy) * cg_flameDamageTrace.fraction;
                CG_FlameCalcOrg(f, t, newOrigin);
                if (t < f->endTimeCopy) {
                    f->driftStartTime = t;
                    VectorCopy(newOrigin, f->localPos);
                } else {
                    if (cg_flameDamageTrace.fraction < 1.0f && (cg_flameDamageTrace.normal[0] != 0 || cg_flameDamageTrace.normal[1] != 0 || cg_flameDamageTrace.normal[2] != 0)) {
                        VectorCopy(cg_flameDamageTrace.normal, f->centerOffset);
                    }
                    if (cg_flameDamageTrace.startsolid) {
                        f->driftSpeed = 0;
                        VectorClear(f->driftDir);
                    } else if (!(cg_flameDamageTrace.surfaceFlags & FLAME_SURF_NOIMPACT)) {
                        f->endTimeCopy = t;
                        f->driftStartTime = t;
                        VectorCopy(f->posCopy, f->localPos);
                        if (cg_flameDamageTrace.fraction != 1.0f) {
                            // reflect off the surface
                            VectorCopy(cg_flameDamageTrace.endpos, f->localPos);
                            f->driftStartTime = t;
                            VectorCopy(f->localPos, f->worldPos);
                            VectorScale(f->driftDir, f->driftSpeed, dir);
                            PM_ClipVelocity(dir, cg_flameDamageTrace.normal, f->driftDir, FLAME_BOUNCE);
                            f->driftSpeed = VectorNormalize(f->driftDir) * FLAME_BOUNCE_SPEED_SCALE;
                            f->alpha = FLAME_BOUNCE_ALPHA;

                            // drop a burning drip where it lands
                            if (!f->damageFrameStamp && cg_flameDamageTrace.entityNum >= cgs.maxclients
                                && (cg_flameDamageTrace.surfaceFlags & FLAME_SURF_KIND_MASK) != FLAME_SURF_KIND_1300
                                && (cg_flameDamageTrace.surfaceFlags & FLAME_SURF_KIND_MASK) != FLAME_SURF_KIND_1400
                                && (cg_flameDamageTrace.surfaceFlags & FLAME_SURF_KIND_MASK) != FLAME_SURF_KIND_0C00) {
                                if (!f->kind && f->ownerSentinel) {
                                    lastTime = cg_flameInfo[f->ownerInfoIndex].lastFlameStamp;
                                    if (lastTime < cg_flameTime - FLAME_DRIP_MIN_INTERVAL
                                        && (lastTime > cg_flameTime || lastTime < cg_flameTime - FLAME_DRIP_MAX_INTERVAL
                                            || VectorDistance(cg_flameInfo[f->ownerInfoIndex].lastFlamePos, f->worldPos) > FLAME_DRIP_MIN_DIST)) {
                                        cg_flameInfo[f->ownerInfoIndex].lastFlameStamp = cg_flameTime;
                                        VectorCopy(f->worldPos, cg_flameInfo[f->ownerInfoIndex].lastFlamePos);
                                        drip = CG_FlameDropDrip(f, __min(f->radius, FLAME_DRIP_MAX_SIZE), FLAME_DRIP_RATE);
                                        if (drip) {
                                            drip->spawnTime = cg_flameTime;
                                            drip->endTime = FLAME_DRIP_LIFE * (rand() / 32768.0f) + (1.0 + 0.5 * (1.0 - fabs(cg_flameDamageTrace.normal[2]))) * FLAME_DRIP_SLOPE_LIFE + drip->spawnTime;
                                            if (rand() / 32768.0f < FLAME_DRIP_SCATTER_CHANCE) {
                                                drip->emitScatterIndex = (float)drip->spawnTime + (float)(drip->endTime - drip->spawnTime) * (FLAME_DRIP_SCATTER_RANGE * (rand() / 32768.0f) + FLAME_DRIP_SCATTER_MIN);
                                            }
                                            drip->lifeRate = FLAME_DRIP_LIFE_COUNT / (drip->endTime - drip->spawnTime);
                                            drip->lifeStartTime = rand() / 32768.0f * (drip->endTime - drip->spawnTime) * drip->lifeRate + cg_flameTime;
                                        }
                                    }
                                }
                                f->ownerSentinel = 0;
                            }
                            f->damageFrameStamp = cg_flameTime;
                        }
                    }
                }
            }
        } else {
            VectorCopy(newOrigin, f->localPos);
            f->driftStartTime = t;
        }
    }

    CG_FlameCalcOrg(f, t, f->worldPos);
    cg_lastFlameChunkProcessed = f;
}
