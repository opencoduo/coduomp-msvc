// Source: uo_cgame_mp_x86.dll 0x30027d10..0x300291b4
//
// CG_AddFlameChunks: the per-frame flame-chunk tick (RTCW cg_flamethrower.c
// CG_AddFlameToScene family). Expires finished chunks, spawns the child, fire and
// smoke chunks each live chunk sheds along its life, advances every chunk, then
// renders the secondary list and reports this frame's flame damage.
//
// Retail facts kept by this source:
// - The unit is /Op: every float assignment and int/float conversion is stored.
// - The child jitter clamp evaluates its rand() expression up to three times.
// - The cvar registration latch is never set (original bug, recorded).
// - The smoke spawn result is used without a NULL test (original bug, recorded).
// - The child-spawn loop is a `for` that advances lifeStartTime in its increment
//   (the Mac while loop): retail reloads the stored field for the rotated test
//   (0x3002904c) and keeps AngleVectors a call. A do-while forwards the sum; a
//   plain while inlines AngleVectors.
// - Local declaration order and the block-scoped trace `end` and second `pick`
//   give retail's frame slots; a function-scope `end` also delays the trace
//   pushes behind its stores.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "math/vector_macros.h"

#include <math.h>
#include <stdlib.h>

#pragma intrinsic(sqrt, pow, fabs)

#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define random() ((float)rand() / 32768.0f)
#define crandom() (2.0f * random() - 1.0f)

/* Evaluates x up to three times, like the windef max/min macros. */
#define FLAME_CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : (x) > (hi) ? (hi) : (x))

/* The size target occupies the dual-role dword at +0x5c. */
#define CG_FLAME_SIZE_MAX(f) (*(float *)&(f)->startSpeedBits)

#define FLAME_CVAR_FLAGS (CVAR_ARCHIVE | CVAR_LATCH)

enum {
    FLAME_CHUNK_KIND_STREAM = 0,
    FLAME_CHUNK_KIND_CHILD = 2,
    FLAME_CHUNK_KIND_FIRE = 3,
    FLAME_CHUNK_KIND_SMOKE = 5
};


void CG_AddFlameChunks(void)
{
    flameChunk_t *f, *next, *child, *smoke;
    flameChunk_t backup, smokeBackup;
    vec3_t org, ang, right, fwd, delta;
    trace_t trace;
    double step, sizeDelta;
    float dist, pick, ownerScale, kindScale;
    int kind, smokeIndex;

    CG_UpdateFlameTime();

    if (!cg_fireFlameChunksCvarsRegistered) {
        trap_Cvar_Register(&cg_rFullscreenCvar, "r_fullscreen", "1", FLAME_CVAR_FLAGS);
        trap_Cvar_Register(&cg_rOverbrightBitsCvar, "r_overbrightbits", "1", FLAME_CVAR_FLAGS);
    } else {
        trap_Cvar_Update(&cg_rFullscreenCvar);
        trap_Cvar_Update(&cg_rOverbrightBitsCvar);
    }

    VectorCopy(cg.refdef.viewaxis[1], cg_flameSpriteSrcRight);
    VectorCopy(cg.refdef.viewaxis[2], cg_flameSpriteSrcUp);
    cg_flameDamageBillboardCount = 0;

    for (f = cg_activeFlameChunks; f; f = next) {
        next = f->next;
        if (f->listMarker) {
            continue;
        }

        if (cg_flameTime > f->endTime || cg_flameTime < f->spawnTime) {
            f->listMarker = 1;
            if (f->kind > 1) {
                CG_FreeFlameChunk(f);
            }
            continue;
        }

        if (f->deadFlag && f->birthTime < cg_flameTime - f->spawnTime) {
            f->listMarker = 1;
            continue;
        }

        if (f->lifeStartTime2 > 0.0 && f->lifeStartTime2 < cg_flameTime) {
            CG_FlameDropDrip(f, 3.0f, 40.0f);
            f->lifeStartTime2 = 0.0;
        }

        if (f->kind == FLAME_CHUNK_KIND_STREAM) {
            float scale = (float)pow(1.0f - f->driftSpeed / 900.0f, 0.8f) + (1.0f - f->lifeFraction);

            f->spawnScale = FLAME_CLAMP(scale, 0.0f, 1.0f);
        }

        for (; f->lifeStartTime > 0.0 && f->lifeRate != 0.0 && f->lifeStartTime < cg_flameTime;
             f->lifeStartTime += random() * step + step / 2.0) {
            step = (f->endTime - f->spawnTime) * f->lifeRate;
            child = CG_SpawnFlameChunk(NULL);
            if (child) {
                f->lifeFraction = (f->lifeStartTime - f->spawnTime) / (f->endTime - f->spawnTime);
                backup = *child;
                *child = *f;
                child->kind = FLAME_CHUNK_KIND_CHILD;
                child->lifeFraction = (f->lifeStartTime - child->spawnTime) / (child->endTime - child->spawnTime);
                CG_AdjustFlameSize(child, f->lifeStartTime);
                CG_MoveFlameChunk(child, f->lifeStartTime);

                if (f->kind) {
                    sizeDelta = 0.0;
                } else {
                    sizeDelta = FLAME_CLAMP((crandom() * 0.15f + pow(1.0f - f->lifeFraction, 3.0) * 1.5
                                             - f->driftSpeed / 900.0f * 0.0f) * 0.3f,
                                            0.0, 0.8f);
                    sizeDelta = (f->endTime - f->lifeStartTime) * sizeDelta;
                }

                if (f->kind == FLAME_CHUNK_KIND_FIRE) {
                    child->boneHandle = 0;
                    child->ownerInfoIndex = ENTITYNUM_WORLD;
                    child->ownerSentinel = -1;
                    if (f->driftSpeed < 1.0f) {
                        if (!f->boneHandle && cg_flameTime + 1300.0 < f->endTime) {
                            vec3_t end;

                            CG_FlameCalcOrg(f, (float)f->lifeStartTime + 1300.0f, org);
                            end[0] = org[0] - f->centerOffset[0] * 4.0f;
                            end[1] = org[1] - f->centerOffset[1] * 4.0f;
                            end[2] = org[2] - f->centerOffset[2] * 4.0f;
                            CG_FlamethrowerTrace(&trace, org, cg_flameTraceMins, end, f->ownerInfoIndex,
                                                 cg_flameTraceMaxs, MASK_PLAYERSOLID);
                            if (!trace.startsolid && trace.fraction == 1.0f) {
                                f->endTime = cg_flameTime;
                            }
                        }
                        if (f->endTimeCopy != 0.0 && fabs(f->centerOffset[2]) < 0.2 && fabs(f->expansionRate) >= 0.0) {
                            f->expansionRate = -0.3f - random() * 2.0f;
                        }
                    }

                    child->spawnTime = f->lifeStartTime;
                    sizeDelta = f->lifeStartTime + 400.0;
                    child->endTime = sizeDelta;
                    if (!f->boneHandle) {
                        child->endTime = sizeDelta + 2400.0;
                        sizeDelta = random() * 600.0;
                        child->endTime -= sizeDelta;
                        child->spawnTime -= sizeDelta;
                        dist = f->radius * 1.5f;
                        pick = FLAME_CLAMP(dist, 60.0f, 120.0f);
                        CG_FLAME_SIZE_MAX(child) = random() * 25.0f + pick;
                        if (CG_FLAME_SIZE_MAX(child) > 290.0f) {
                            CG_FLAME_SIZE_MAX(child) = 290.0f;
                        }
                        child->radius = CG_FLAME_SIZE_MAX(child) / 2.0f;
                        child->sizeRate = CG_FlameGetSizeRate(child) * 14.5f;
                        child->expansionRate = f->expansionRate - 20.0f - (1.0f - f->centerOffset[2]) * 5.0f;
                        child->spawnScale = (float)pow(1.0f - f->lifeFraction, 0.75f) * 0.5f + 0.1f;
                    } else {
                        child->endTime = f->lifeStartTime + 1600.0;
                        if (f->boneHandle) {
                            CG_FLAME_SIZE_MAX(child) = f->radius;
                        } else {
                            float pick;

                            dist = f->radius * 1.5f;
                            pick = FLAME_CLAMP(dist, 60.0f, 120.0f);
                            CG_FLAME_SIZE_MAX(child) = random() * 25.0f + pick;
                        }
                        if (CG_FLAME_SIZE_MAX(child) > 290.0f) {
                            CG_FLAME_SIZE_MAX(child) = 290.0f;
                        }
                        child->radius = CG_FLAME_SIZE_MAX(child) / 10.0f;
                        child->sizeRate = CG_FlameGetSizeRate(child);
                        child->expansionRate = f->radius * -0.35f;
                        child->spawnScale = ((float)pow(1.0f - f->lifeFraction, 0.75f) + 1.0f) * 0.5f;
                        if (cg_entities[f->ownerInfoIndex].currentState.eType == ET_VEHICLE) {
                            child->endTime += 800.0;
                            child->expansionRate *= 1.5;
                        }
                    }

                    vectoangles(f->centerOffset, ang);
                    AngleVectors(ang, fwd, right, NULL);
                    child->driftDir[0] = crandom() * right[0];
                    child->driftDir[1] = crandom() * right[1];
                    child->driftDir[2] = crandom() * right[2];
                    /* The parentheses (same association) are c2 op269
                     * records with no code: these twelve put the block's
                     * record count past the second 81-record scheduler window,
                     * so the join copy that restores f (`mov ebx,edi`) is
                     * scheduled alone after the radiusBaseA store as retail
                     * (0x30028843) instead of in the idiv latency. */
                    child->driftDir[0] += (((random() * 0.45f + 0.25f) * (1.0f - ((float)fabs(f->centerOffset[2])))) * fwd[0]);
                    child->driftDir[1] += (((random() * 0.45f + 0.25f) * (1.0f - ((float)fabs(f->centerOffset[2])))) * fwd[1]);
                    child->driftDir[2] += (((random() * 0.45f + 0.25f) * (1.0f - ((float)fabs(f->centerOffset[2])))) * fwd[2]);
                    VectorNormalize(child->driftDir);
                    child->driftSpeed = ((random() * ((float)fabs(f->expansionRate))) * (1.0f - f->lifeFraction)) + 2.0f;
                    child->alpha = 0;
                    VectorCopy(f->worldPos, child->localPos);
                    VectorCopy(f->worldPos, child->worldPos);
                    child->driftStartTime = f->lifeStartTime;
                    child->lifeStartTime = -1.0;
                    child->radiusBaseA = rand() % 360;
                } else if (f->ownerInfoIndex != cg.snap->ps.psClientNum) {
                    child->spawnTime -= sizeDelta;
                    child->endTime -= sizeDelta * 2.0;
                } else {
                    child->spawnTime -= (pow(f->lifeFraction, 0.5) + 1.0) * sizeDelta;
                    child->endTime -= (pow(f->lifeFraction, 0.5) + 1.0) * sizeDelta;
                }

                child->lifeStartTime = -1.0;
                child->lifeStartTime2 = 0.0;
                child->parent = backup.parent;
                child->next = backup.next;
                child->emitCounter = -1;
                child->listNext = backup.listNext;
                child->prev = backup.prev;
                child->listPrev = backup.listPrev;
                child->emitScatterIndex = 0;

                if (f->kind == FLAME_CHUNK_KIND_STREAM) {
                    VectorCopy(cg_flameInfo[f->ownerInfoIndex].emitDir, child->emitBasis);
                    VectorCopy(cg_flameInfo[f->ownerInfoIndex].prevEmitOrigin, child->emitOrigin);
                    child->expansionRate = (random() * 3.0f + ((1.0f - (float)pow(f->driftSpeed / 900.0f, 2.0f)) + 1.0f) * 0.0f
                                            + (float)pow(child->radius / 290.0f, 2.0f) * 16.0f
                                            + (float)pow(f->lifeFraction, 1.0f) * 10.0f)
                                           * (f->expansionRate / 60.0f) * -2.25f;
                    child->smokeDensityRate = (random() * 0.0 + (float)pow(1.0f - f->lifeFraction, 5.0f) * 0.5f + 0.2f)
                                              * ((child->smokeDensityRate * 0.25f + 105.0f) * 0.75f);
                    if (cg_flameInfo[f->ownerClientNum].clientFrame >= cg.clientFrame - 1) {
                        child->radius += (1.0f - (float)pow(1.0f - f->lifeFraction, 4.0f)) * 20.0f;
                    }
                    child->spawnTimeCopy = f->lifeStartTime;
                    child->smokeDensityRate = FLAME_CLAMP(child->smokeDensityRate, 0.0f, 290.0f);
                    child->alpha = 0.15f;
                    CG_FLAME_SIZE_MAX(child) = 140.0f - child->smokeDensityRate;
                    child->radiusBaseA += rand() % 15;
                    child->spawnScale = (float)pow(1.0f - f->lifeFraction, 2.0f) * 0.65f + 0.35f;
                    if (f->ownerInfoIndex == cg.snap->ps.psClientNum) {
                        child->driftSpeed *= child->lifeFraction * 0.2f + 0.1f;
                    } else {
                        child->driftSpeed *= 0.25f;
                    }
                }

                if (!f->boneHandle && f->kind != FLAME_CHUNK_KIND_CHILD && f->lifeFraction > 0.02f
                    && f->lifeFraction < 0.8) {
                    kindScale = (f->kind == FLAME_CHUNK_KIND_FIRE) ? 1.0f : 0.5f;
                    ownerScale = (f->ownerInfoIndex != cg.snap->ps.psClientNum) ? 0.5f : 1.0f;
                    if (random() < (float)pow(f->driftSpeed / 900.0f, 2.0f) * ownerScale * kindScale) {
                        smokeIndex = rand() % 6;
                        smoke = CG_SpawnFlameChunk(NULL);
                        smokeBackup = *smoke;
                        *smoke = *child;
                        smoke->kind = FLAME_CHUNK_KIND_SMOKE;
                        smoke->emitCounter = -1;
                        smoke->parent = smokeBackup.parent;
                        smoke->next = smokeBackup.next;
                        smoke->listNext = smokeBackup.listNext;
                        smoke->prev = smokeBackup.prev;
                        smoke->listPrev = smokeBackup.listPrev;
                        smoke->lifeStartTime = -1.0;
                        smoke->lifeStartTime2 = 0.0;
                        smoke->emitScatterIndex = 0;
                        smoke->ownerInfoIndex = ENTITYNUM_WORLD;
                        dist = (f->lifeFraction * 1.85f + 0.55f) * smoke->expansionRate;
                        smoke->expansionRate = FLAME_CLAMP(dist, -15.0f, -2.0f);
                        CG_FLAME_SIZE_MAX(smoke) = smoke->radius * 3.5f + 20.0f;
                        if (CG_FLAME_SIZE_MAX(smoke) > 290.0f) {
                            CG_FLAME_SIZE_MAX(smoke) = 290.0f;
                        }
                        smoke->radius = CG_FLAME_SIZE_MAX(smoke) / 20.0f;
                        smoke->spawnTimeCopy = f->lifeStartTime;
                        smoke->localPos[2] = smoke->worldPos[2] = f->radius * 0.19f + smoke->worldPos[2] + 6.0f;
                        smoke->radiusBaseA = crandom() * 25.0f + 180.0f;
                        smoke->overrideMaterial = cg_flameSmokeMaterials[smokeIndex];
                        smoke->spawnTime = f->lifeStartTime;
                        smoke->endTime = random() * 2600.0 + f->lifeStartTime + 1600.0;
                        smoke->sizeRate = CG_FlameGetSizeRate(smoke);
                        smoke->lifeFraction = (f->lifeStartTime - smoke->spawnTime) / (smoke->endTime - smoke->spawnTime);
                        CG_AdjustFlameSize(smoke, f->lifeStartTime);
                        CG_MoveFlameChunk(smoke, f->lifeStartTime);
                    }
                }

                child->lifeFraction = (cg_flameTime - child->spawnTime) / (child->endTime - child->spawnTime);
                CG_AdjustFlameSize(child, cg_flameTime);
                CG_MoveFlameChunk(child, cg_flameTime);

                kind = f->kind;
                if (kind < FLAME_CHUNK_KIND_CHILD) {
                    f->lifeRate = step = (f->lifeFraction * 2.0 + 1.0) * f->lifeRate;
                    step = (f->endTime - f->spawnTime) * step;
                }
                VectorSubtract(cg.refdef.vieworg, f->worldPos, delta);
                /* The inlined /Op VectorLength narrows its return through a temporary
                 * before dist (0x30028fb3). The Mac calls VectorDistance(f->worldPos,
                 * vieworg); inlined here that folds the temporary into dist. */
                dist = VectorLength(delta);
                if (dist < 2.0f) {
                    dist = 2.0f;
                }
                if (!kind && f->ownerInfoIndex != cg.snap->ps.psClientNum && f->radius * 4.0f > dist) {
                    step *= f->radius * 4.0 / dist;
                }
            }
        }

        f->lifeFraction = (cg_flameTime - f->spawnTime) / (f->endTime - f->spawnTime);
        CG_AdjustFlameSize(f, cg_flameTime);
        CG_MoveFlameChunk(f, cg_flameTime);
    }

    if (cg_flameInfo[cg.snap->ps.psClientNum].activeUntil < cg_flameTime) {
        cg_flameDamageTakenThisFrame = 0;
    }

    for (f = cg_flameChunkList; f; f = next) {
        next = f->listNext;
        if (f->listMarker) {
            if (cg_flameInfo[f->ownerInfoIndex].ownerChunk == f) {
                cg_flameInfo[f->ownerInfoIndex].ownerChunk = NULL;
                cg_flameInfo[f->ownerInfoIndex].clientFrame = 0;
            }
            CG_FreeFlameChunk(f);
        } else if (!f->deadFlag || cg_flameInfo[f->ownerInfoIndex].ownerChunk == f) {
            CG_AddFlameToScene(f);
        }
    }

    if (cg_flameInfo[cg.snap->ps.psClientNum].activeUntil < cg_flameTime) {
        cg_flameInfo[cg.snap->ps.psClientNum].activeUntil = cg_flameTime + 100;
    }

    trap_SetUserCmdFlameDamage(cg_flameDamageTakenThisFrame);
    CG_UpdateFlamethrowerSounds();
}
