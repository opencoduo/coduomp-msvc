// Source: uo_cgame_mp_x86.dll 0x30029210..0x3002972c
//
// CG_UpdateFlamethrowerSounds — per-frame update of the client's flamethrower /
// catch-fire looping sound envelopes:
//   1. Advance the flame clock (2 * cg.time) and the clamped frame delta.
//   2. Walk cg_flameChunkList (listNext), accumulating each owner's envA/envB
//      sound envelopes, playing the stream and fire sounds for live emitters,
//      and starting the catch-fire loop for bone-attached chunks that have not
//      yet burnt out.
//   3. Decay every owner's envelopes and play the cooldown sound once a stale
//      emitter still has a nonzero envelope.
// The Mac CG_UpdateFlamethrowerSounds has the same size and call sequence.
//
// Machine-code facts:
//   - floor (0x3005bcd0) takes 2 * cg.time; _ftol2 truncates its result.
//   - The child-size reduction reads the head chunk's lifeFraction for every
//     child (original behavior) and its maximum is never consumed.
//   - The catch-fire loop is started with a constant 1.0 blend.
//   - The previous-time reset as an if / else if keeps the old time in ECX and
//     cg.time in EAX (0x30029232); the Mac body tests both in one `||`.
//   - The live-emitter tests read f->ownerInfoIndex directly and the stream
//     block reassigns `owner` from it: retail copies x/y right after the IMUL,
//     recomputes owner * 3 in ESI (0x30029517) and keeps the stream alias in
//     EDX. Tests through `owner` keep owner * 3 live; the height written first
//     or read through f->ownerInfoIndex after the copies moves or reloads it.

#include "reference_client_crt.h"
#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"
#include "math/vector_macros.h"

#include <math.h>
#include <stdlib.h>

#define FLAME_CHUNK_KIND_NO_SOUND 2
#define FLAME_CHUNK_KIND_ON_BONE 3
#define FLAME_SOUND_PATH_STREAM 1
#define FLAME_MAX_SOUND_SIZE 100000.0f
#define FLAME_STREAM_DISTANCE 4000.0f

void CG_UpdateFlamethrowerSounds(void)
{
    flameChunk_t *f, *trav;
    int deltaTime;
    float maxSize;
    float size;
    float frameSec;
    float decay;
    double burnLeft;
    float burn;
    vec3_t streamOrigin;
    vec3_t fireOrigin;
    snd_alias_t *lowAlias;
    snd_alias_t *highAlias;
    int owner;
    int i;

    CG_UpdateFlameTime();

    if (!cg_flameSoundsPrevTime) {
        cg_flameSoundsPrevTime = cg.time;
    } else if (cg_flameSoundsPrevTime > cg.time) {
        cg_flameSoundsPrevTime = cg.time;
    }
    deltaTime = cg.time - cg_flameSoundsPrevTime;
    cg_flameSoundsPrevTime = cg.time;

    for (f = cg_flameChunkList; f; f = f->listNext) {
        if (cg_flameInfo[f->ownerInfoIndex].soundActiveFlag) {
            continue;
        }
        if (f->kind == FLAME_CHUNK_KIND_NO_SOUND) {
            continue;
        }
        owner = f->ownerInfoIndex;

        if (cg_flameSoundLoops[owner].frameOwner != cg_flameTime) {
            cg_flameSoundLoops[owner].envA += (float)(deltaTime * 0.001f) * 2.2f;
            if (cg_flameSoundLoops[owner].envA > 1.0f) {
                cg_flameSoundLoops[owner].envA = 1.0f;
            }
            if (cg_flameInfo[owner].clientFrame < cg.clientFrame - 1
                || cg_flameInfo[owner].soundPathFlag != FLAME_SOUND_PATH_STREAM) {
                cg_flameSoundLoops[f->ownerInfoIndex].envB += (float)(cg.frametime * 0.001f) * f->soundAmpRate * 5.0f;
                if (cg_flameSoundLoops[f->ownerInfoIndex].envB > 1.0) {
                    cg_flameSoundLoops[f->ownerInfoIndex].envB = 1.0f;
                }
            }
        }
        cg_flameSoundLoops[f->ownerInfoIndex].frameOwner = cg_flameTime;

        if (cg_flameInfo[f->ownerInfoIndex].clientFrame >= cg.clientFrame - 1
            && cg_flameInfo[f->ownerInfoIndex].ownerChunk == f
            && cg_flameInfo[f->ownerInfoIndex].soundPathFlag == FLAME_SOUND_PATH_STREAM) {
            cg_flameSoundLoops[f->ownerInfoIndex].envB += (float)(cg.frametime * 0.001f) * f->soundAmpRate * 0.5f;
            if (cg_flameSoundLoops[f->ownerInfoIndex].envB > 1.0) {
                cg_flameSoundLoops[f->ownerInfoIndex].envB = 1.0f;
            }
        }

        maxSize = 0;
        for (trav = f->parent; trav; trav = trav->parent) {
            if (trav->kind) {
                continue;
            }
            size = 0;
            if (f->lifeFraction < 0.9) {
                size = pow(__min(trav->radius * (1.0f / 290.0f), 1.0f), 1.0);
            }
            if (size > maxSize) {
                maxSize = size;
            }
            if (maxSize > FLAME_MAX_SOUND_SIZE) {
                maxSize = FLAME_MAX_SOUND_SIZE;
            }
        }

        if (f->kind != FLAME_CHUNK_KIND_ON_BONE) {
            if (cg_flameInfo[f->ownerInfoIndex].activeFlag && cg_flameInfo[f->ownerInfoIndex].clientFrame >= cg.clientFrame - 1
                && cg_flameInfo[f->ownerInfoIndex].lastUpdateTime != cg_flameTime) {
                if (cgs.media.flameStreamSound && cg_flameSoundLoops[f->ownerInfoIndex].envB != 0.0f) {
                    owner = f->ownerInfoIndex;
                    streamOrigin[0] = cg_entities[owner].lerpOrigin[0];
                    streamOrigin[1] = cg_entities[owner].lerpOrigin[1];
                    streamOrigin[2] = cg_entities[owner].lerpOrigin[2] + (1.0f - cg_flameSoundLoops[owner].envB) * FLAME_STREAM_DISTANCE;
                    CG_PlaySoundAliasByName(owner, streamOrigin, cgs.media.flameStreamSound);
                }
                if (cgs.media.flameFireSound) {
                    CG_FlameCalcOrg(f, cg_flameTime, fireOrigin);
                    CG_PlaySoundAliasByName(ENTITYNUM_WORLD, fireOrigin, cgs.media.flameFireSound);
                }
                cg_flameInfo[f->ownerInfoIndex].lastUpdateTime = cg_flameTime;
                continue;
            }
        }
        if (f->kind != FLAME_CHUNK_KIND_ON_BONE) {
            continue;
        }

        burnLeft = (f->endTime - cg_flameTime) * (1.0 / 3000.0);
        burn = (burnLeft < 0.0) ? 0.0 : ((burnLeft > 1.0) ? 1.0 : burnLeft);
        if (burn > 0.0f) {
            lowAlias = trap_Com_PickSoundAlias("fl_catch_fire_low", f->worldPos);
            highAlias = trap_Com_PickSoundAlias("fl_catch_fire_high", f->worldPos);
            trap_MSS_PlayBlendedSoundAliases(lowAlias, highAlias, 1.0f, ENTITYNUM_WORLD, f->worldPos, 0);
        }
    }

    frameSec = deltaTime * 0.001f;
    decay = frameSec * 4.0f;
    for (i = 0; i < FLAME_INFO_COUNT; i++) {
        if (cg_flameSoundLoops[i].envA != 0.0f) {
            cg_flameSoundLoops[i].envA -= frameSec * 2;
        }
        if (cg_flameSoundLoops[i].envA < 0.0f) {
            cg_flameSoundLoops[i].envA = 0.0f;
        }
        cg_flameSoundLoops[i].envB -= decay;
        if (cgs.media.flameCooldownSound && cg_flameSoundLoops[i].envB != 0.0f && cg_flameInfo[i].activeFlag
            && cg_flameInfo[i].clientFrame < cg.clientFrame - 1) {
            cg_flameInfo[i].activeFlag = 0;
            CG_PlaySoundAliasByName(i, cg_entities[i].lerpOrigin, cgs.media.flameCooldownSound);
        }
        if (cg_flameSoundLoops[i].envB < 0.0f) {
            cg_flameSoundLoops[i].envB = 0.0f;
        }
    }
}
