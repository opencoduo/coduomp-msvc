// Source: uo_cgame_mp_x86.dll 0x30023d50..0x30023fce
//
// CG_SpawnFlameChunkOnBone (0x30023d50) — allocate one flame chunk from the pool
// and attach it to a named bone/tag of a client entity's DObj skeleton, stamping
// its trajectory and lifetime and computing its initial world position.
// It is REJECTED: this routine allocates a flame chunk
//   (CG_SpawnFlameChunk 0x30025600), prints "Out of flame chunks\n" (0x300777b8)
//   on pool exhaustion, resolves a bone/tag index via the DObj traps
//   0xa5/0xb2, and stamps a flame-chunk record; it is the flame-chunk-on-bone
//   spawner, not a spectator end-of-frame routine. The existing shared decl in
//   client_recovered.h already names it CG_SpawnFlameChunkOnBone; this
//   reconstruction confirms that identity and the declared signature.
//
// Entry ABI (proven from the machine code and the sole caller at 0x30024031):
//   * slot         -> EAX          (register-passed centity_t*, may be NULL)
//   * pos          -> stack arg0   (E+4;  an optional explicit vec3 spawn point, NULL => bone tag)
//   * boneName     -> stack arg1   (E+8;  const char*, the tag/bone name)
//   * durationMsec -> stack arg2   (E+0xc; int, e.g. 3500 at the caller)
//   * startSpeed   -> stack arg3   (E+0x10; float, e.g. 60.0f (0x42700000) at the caller)
//   * count        -> stack arg4   (E+0x14; int, e.g. 20 at the caller)
//   Caller-cleaned cdecl (plain RET, no immediate). This exactly matches the
//   existing decl `void CG_SpawnFlameChunkOnBone(centity_t *slot,
//   const vec3_t pos, const char *boneName, int32_t durationMsec,
//   float startSpeed, int32_t count)`; no decl change was needed.
//
// Machine-code facts preserved:
//   * All time stamps (field_48/50/68/80/130/138) are x87 DOUBLE (FILD/FST/FSTP
//     QWORD); the two chunk-local coordinate runs and the sprite radius are
//     singles. cg_flameTime (0x300ab718) is read via FILD as a signed int.
//   * The bone-attached path transforms `pos` into bone-local space:
//     d = pos - worldBone.translation(row3); field_70/74/78 = worldBone.basis · d.
//   * The final EDX store of field_78 carries the third dot-product component as
//     raw float bits (MOV, not FSTP); modeled as an ordinary float assignment.
//   * The world-to-bone transform calls the original DObjSkel2MatrixMultiply43
//     (0x3004ab30) and AnglesToAxis (0x3004c200), as CG_DObjGetWorldTagMatrix
//     does; the X difference stays on the x87 stack while Y and Z are stored.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "math/vector_macros.h"

#define FLAME_CHUNK_KIND_ON_BONE 3
#define FLAME_CHUNK_WORLD_OWNER_INFO_INDEX 1022
#define FLAME_CHUNK_SOUND_AMP_RATE 1.0f
/* The size target occupies the dual-role dword at +0x5c. */
#define CG_FLAME_SIZE_MAX(f) (*(float *)&(f)->startSpeedBits)

void CG_SpawnFlameChunkOnBone(centity_t *slot, const vec3_t pos, const char *boneName, int32_t durationMsec,
                              float startSpeed, int32_t count)
{
    DObj *dobj = NULL;
    flameChunk_t *chunk;
    DObjSkelMat *boneMatrices;
    matrix43_t local;
    DObjSkelMat world;
    vec3_t diff;
    vec3_t boneLocal;
    int boneIndex;

    if (slot && !slot->currentValid) {
        return;
    }

    chunk = CG_SpawnFlameChunk(NULL);
    if (!chunk) {
        CG_Printf("Out of flame chunks\n");
        return;
    }

    chunk->spawnTimeCopy = cg_flameTime;
    chunk->kind = FLAME_CHUNK_KIND_ON_BONE;
    chunk->startSpeed = startSpeed;
    chunk->radius = startSpeed;
    CG_FLAME_SIZE_MAX(chunk) = startSpeed;
    chunk->smokeDensityRate = 0;

    if (slot) {
        chunk->ownerInfoIndex = slot->currentState.number;
        if (boneName) {
            dobj = trap_GetDObj(chunk->ownerInfoIndex);
            chunk->boneHandle = trap_DObjGetBoneIndex(dobj, boneName) + 1;
        }
    } else {
        chunk->ownerInfoIndex = FLAME_CHUNK_WORLD_OWNER_INFO_INDEX;
    }

    chunk->ownerClientNum = chunk->ownerInfoIndex;
    chunk->spawnTime = cg_flameTime;
    chunk->endTime = chunk->spawnTime + durationMsec * 2.0;

    if (pos) {
        if (chunk->boneHandle) {
            boneIndex = chunk->boneHandle - 1;
            CG_DObjCalcBone(dobj, &cg_entities[chunk->ownerInfoIndex], boneIndex);
            boneMatrices = trap_DObjGetMatrixArray(dobj);
            AnglesToAxis(cg_entities[chunk->ownerInfoIndex].lerpAngles, local.axis);
            VectorCopy(cg_entities[chunk->ownerInfoIndex].lerpOrigin, local.origin);
            DObjSkel2MatrixMultiply43(&boneMatrices[chunk->boneHandle - 1], &local, &world);

            diff[0] = pos[0] - world.origin[0];
            diff[1] = pos[1] - world.origin[1];
            diff[2] = pos[2] - world.origin[2];
            boneLocal[0] = diff[0] * world.axis[0][0] + diff[1] * world.axis[0][1] + diff[2] * world.axis[0][2];
            boneLocal[1] = diff[0] * world.axis[1][0] + diff[1] * world.axis[1][1] + diff[2] * world.axis[1][2];
            boneLocal[2] = diff[0] * world.axis[2][0] + diff[1] * world.axis[2][1] + diff[2] * world.axis[2][2];
            VectorCopy(boneLocal, chunk->localPos);
        } else {
            VectorCopy(pos, chunk->localPos);
        }
    }

    chunk->driftStartTime = cg_flameTime;
    chunk->soundAmpRate = FLAME_CHUNK_SOUND_AMP_RATE;
    chunk->lifeFraction = 0;
    chunk->lifeRate = count * 2.0 / (chunk->endTime - chunk->spawnTime);
    chunk->lifeStartTime = cg_flameTime;
    CG_FlameCalcOrg(chunk, cg_flameTime, chunk->worldPos);
    chunk->driftStartTime = cg_flameTime;
}
