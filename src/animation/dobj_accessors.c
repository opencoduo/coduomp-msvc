#ifndef DOBJ_ACCESSORS_C_DECLS
#define DOBJ_ACCESSORS_C_DECLS
#include "animation_private.h"

#include <stddef.h>
#endif /* DOBJ_ACCESSORS_C_DECLS */

#if !defined(DOBJ_ACCESSORS_C_PIECE) || DOBJ_ACCESSORS_C_PIECE == 1
/* Sources: CoDUOMP.exe 0x00493b50 and coduo_lnxded 0x080c5562. */
qboolean DObjIgnoreCollision(const DObj *obj, int modelIndex)
{
    return (obj->collisionSkipModelMask & (1 << modelIndex)) != 0;
}
#endif

#if !defined(DOBJ_ACCESSORS_C_PIECE) || DOBJ_ACCESSORS_C_PIECE == 2
/* Sources: CoDUOMP.exe 0x00493cf0 and coduo_lnxded 0x080c557a. */
int32_t DObjGetBoneIndexInternal(const DObj *obj, uint16_t partName)
{
    int32_t modelBoneBase = 0;
    int32_t modelIndex;

    for (modelIndex = 0; modelIndex < obj->modelCount;
         ++modelIndex) {
        const XModel *model = obj->models[modelIndex];
        int32_t modelBoneIndex = XModelGetBoneIndex(model, partName);

        if (modelBoneIndex >= 0) {
            return modelBoneBase + modelBoneIndex;
        }
        modelBoneBase += XModelNumBones(model);
    }
    return DOBJ_PART_INDEX_NOT_FOUND;
}
#endif

#if !defined(DOBJ_ACCESSORS_C_PIECE) || DOBJ_ACCESSORS_C_PIECE == 3
/* Sources: CoDUOMP.exe 0x004941e0 and coduo_lnxded 0x080c5c08. */
qboolean DObjSkelIsBoneUpToDate(const DObj *obj, int32_t boneIndex)
{
    /* 0x004941e0 reads the byte with MOVSX and tests an int mask. */
    const char *blockedPartBytes = (const char *)obj->evaluationStorage->blockedPartBits;

    return (blockedPartBytes[boneIndex >> 3] & (1 << (boneIndex & 7))) != 0;
}

/* Sources: CoDUOMP.exe 0x00494200 and coduo_lnxded 0x080c5c36. */
qboolean DObjSkelAreBonesUpToDate(const DObj *obj,
                                  const uint32_t *partBits)
{
    const dobj_eval_storage_t *storage = obj->evaluationStorage;
    int32_t wordIndex;

    for (wordIndex = 0;
         wordIndex < DOBJ_PART_BITSET_WORD_COUNT; ++wordIndex) {
        if ((~storage->blockedPartBits[wordIndex] & partBits[wordIndex]) !=
            0) {
            return qfalse;
        }
    }
    return qtrue;
}
#endif

#if !defined(DOBJ_ACCESSORS_C_PIECE) || DOBJ_ACCESSORS_C_PIECE == 4
/* Sources: CoDUOMP.exe 0x00494c50 and coduo_lnxded 0x080c6a24.
 * Name: exact same-version Mac symbol DObjGetAllocSkelSize. */
int32_t DObjGetAllocSkelSize(const DObj *obj)
{
    return (int32_t)(sizeof(dobj_eval_storage_t) +
                     (size_t)obj->boneCount * sizeof(DObjAnimMat) * 3U);
}

/* Sources: CoDUOMP.exe 0x00494c60 and coduo_lnxded 0x080c6a4a.
 * Name: exact same-version Mac symbol DObjSkelExists (Mac 0xf3da0 stores the
 * key and clears the storage on a miss, as this body does). */
qboolean DObjSkelExists(DObj *obj, int32_t key)
{
    if (obj->skeletonCacheKey == key) {
        return obj->evaluationStorage != NULL ? qtrue : qfalse;
    }

    obj->skeletonCacheKey = key;
    obj->unknownState10 = 0;
    obj->evaluationStorage = NULL;
    return qfalse;
}

/* Sources: CoDUOMP.exe 0x00494c90 and coduo_lnxded 0x080c6a96.
 * Name: descriptive; the Mac build has no counterpart of this pure key test
 * (no retail direct callers; LTCG keeps the external body). */
qboolean DObjSkelIsCurrent(const DObj *obj, int32_t key)
{
    return obj->skeletonCacheKey == key && obj->evaluationStorage != NULL
               ? qtrue
               : qfalse;
}

/* Sources: CoDUOMP.exe 0x00494cb0 and coduo_lnxded 0x080c6ac4.
 * Name: exact same-version Mac symbol DObjCreateSkel. */
void DObjCreateSkel(DObj *obj, dobj_eval_storage_t *storage)
{
    int32_t wordIndex;

    obj->evaluationStorage = storage;
    for (wordIndex = 0;
         wordIndex < DOBJ_PART_BITSET_WORD_COUNT; ++wordIndex) {
        storage->evaluatedPartBits[wordIndex] = 0;
        storage->controlPartBits[wordIndex] = 0;
        storage->blockedPartBits[wordIndex] = 0;
    }
}

/* Sources: CoDUOMP.exe 0x00494ce0 and coduo_lnxded 0x080c6b1a.
 * Name: same-version Mac symbol DObjGetNumModels. */
int DObjGetNumModels(const DObj *obj)
{
    return obj->modelCount;
}

/* Sources: CoDUOMP.exe 0x00494cf0 and coduo_lnxded 0x080c6b26.
 * Name: same-version Mac symbol DObjGetModel. */
XModel *DObjGetModel(const DObj *obj, int32_t modelIndex)
{
    return obj->models[modelIndex];
}

/* Sources: CoDUOMP.exe 0x00494d00 and coduo_lnxded 0x080c6b36. */
void DObjGetBounds(const DObj *obj, vec3_t mins, vec3_t maxs)
{
    XModelGetBounds(obj->models[0], mins, maxs);
}

/* Sources: CoDUOMP.exe 0x00494d30 and coduo_lnxded 0x080c6b5a.
 * Name: exact same-version Mac symbol DObjGetRotTransArray. */
DObjAnimMat *DObjGetRotTransArray(const DObj *obj)
{
    /* The pose tail is a separate array after the matrix bytes, not another matrix element. */
    return (DObjAnimMat *)&obj->evaluationStorage->matrices[obj->boneCount];
}
#endif

#if !defined(DOBJ_ACCESSORS_C_PIECE) || DOBJ_ACCESSORS_C_PIECE == 5
/* Sources: CoDUOMP.exe 0x00494da0 and coduo_lnxded 0x080c6bf4.
 * Name: exact same-version Mac symbol DObjSetRotTransIndex. */
qboolean DObjSetRotTransIndex(DObj *obj, const uint8_t *partBits,
                              int32_t boneIndex)
{
    int32_t byteIndex;
    int32_t bit;
    dobj_eval_storage_t *storage;

    byteIndex = boneIndex >> 3;
    bit = 1 << (boneIndex & 7);

    if (!(((const char *)partBits)[byteIndex] & bit))
        return qfalse;
    storage = obj->evaluationStorage;
    if (((char *)storage->blockedPartBits)[byteIndex] & bit)
        return qfalse;

    ((char *)storage->evaluatedPartBits)[byteIndex] |= bit;
    return qtrue;
}

/* Sources: CoDUOMP.exe 0x00494de0 and coduo_lnxded 0x080c6c76.
 * Name: exact same-version Mac symbol DObjSetControlRotTransIndex. */
qboolean DObjSetControlRotTransIndex(DObj *obj,
                                     const uint8_t *partBits,
                                     int32_t boneIndex)
{
    int32_t byteIndex;
    int32_t bit;
    dobj_eval_storage_t *storage;

    byteIndex = boneIndex >> 3;
    bit = 1 << (boneIndex & 7);

    if (!(((const char *)partBits)[byteIndex] & bit))
        return qfalse;
    storage = obj->evaluationStorage;
    if (((char *)storage->blockedPartBits)[byteIndex] & bit)
        return qfalse;

    ((char *)storage->controlPartBits)[byteIndex] |= bit;
    ((char *)storage->evaluatedPartBits)[byteIndex] |= bit;
    return qtrue;
}
#endif

#if !defined(DOBJ_ACCESSORS_C_PIECE) || DOBJ_ACCESSORS_C_PIECE == 6
/* Sources: CoDUOMP.exe 0x004950d0 and coduo_lnxded 0x080c70f0.
 * Name: same-version Mac symbol DObjGetBoneIndex. */
int32_t DObjGetBoneIndex(const DObj *obj, const char *tagName)
{
    uint16_t partName;

    partName = SL_FindLowercaseString(tagName);
    if (partName) {
        return DObjGetBoneIndexInternal(obj, partName);
    }
    return DOBJ_PART_INDEX_NOT_FOUND;
}

/* Sources: CoDUOMP.exe 0x004950f0 and coduo_lnxded 0x080c7136.
 * Name: same-version Mac symbol DObjGetBoneName. SL_ConvertToString returns
 * NULL for the zero handle, making the two original call lowerings equivalent. */
const char *DObjGetBoneName(const DObj *obj, int32_t boneIndex)
{
    int32_t numModels;
    int32_t modelBoneBase;
    int32_t modelIndex;

    /* Linux 0x080c7136 keeps the model count, the part-name table, its count
     * and the local index in locals, then re-reads the count for the running
     * base (retail 0x495120). */
    numModels = obj->modelCount;
    modelBoneBase = 0;
    for (modelIndex = 0; modelIndex < numModels; ++modelIndex) {
        const XModel *model = obj->models[modelIndex];
        const XModelPartNameTable *table = model->info->parts->data.xmodelParts->partNameTableSlot->partNameTable;
        int32_t modelBoneCount = table->count;
        int32_t localBoneIndex = boneIndex - modelBoneBase;

        if (localBoneIndex < modelBoneCount) {
            return SL_ConvertToString(table->handles[localBoneIndex]);
        }
        modelBoneBase += XModelNumBones(model);
    }
    return NULL;
}

/* Sources: CoDUOMP.exe 0x00495150 and coduo_lnxded 0x080c71dc. */
XAnimTree *DObjGetTree(const DObj *obj)
{
    return obj->runtimeTree;
}
#endif

#if !defined(DOBJ_ACCESSORS_C_PIECE) || DOBJ_ACCESSORS_C_PIECE == 7
/* Sources: CoDUOMP.exe 0x00495190 and coduo_lnxded 0x080c7232. */
int32_t DObjNumBones(const DObj *obj)
{
    return obj->boneCount;
}
#endif

#if !defined(DOBJ_ACCESSORS_C_PIECE) || DOBJ_ACCESSORS_C_PIECE == 8
/* Sources: CoDUOMP.exe 0x004959f0 and coduo_lnxded 0x080c7d10.
 * Name and signature: exact same-version Mac symbol DObjGetLodForDist. */
int32_t DObjGetLodForDist(const DObj *obj, int32_t modelIndex,
                          float distance)
{
    return XModelGetLodForDist(obj->models[modelIndex], distance);
}

/* Sources: CoDUOMP.exe 0x00495a00 and coduo_lnxded 0x080c7d32. */
qboolean DObjHasContents(const DObj *obj, int32_t contentsMask)
{
    int32_t modelIndex;

    for (modelIndex = 0; modelIndex < obj->modelCount;
         ++modelIndex) {
        if ((XModelGetContents(obj->models[modelIndex]) & contentsMask) !=
            0) {
            return qtrue;
        }
    }
    return qfalse;
}
#endif
