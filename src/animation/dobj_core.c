#ifndef DOBJ_CORE_C_DECLS
#define DOBJ_CORE_C_DECLS
#include "compat/coduo_compiler.h"
#include "animation_private.h"
#include "math/q_math.h"

#include <malloc.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define Vector4Copy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2], (b)[3] = (a)[3])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))
#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)
#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
/* coduo_lnxded 0x080c56ca seeds the per-model remap target with -1. */
#define DOBJ_REMAP_TARGET_UNSET (-1)

enum {
    DOBJ_DEFAULT_TRACE_REMAP_PAYLOAD_SIZE = 0x11,
    DOBJ_DEFAULT_TRACE_REMAP_STORAGE_BYTES = 0x14,
    DOBJ_DEFAULT_TRACE_REMAP_STRING_TYPE = 0x0c,
    DOBJ_PART_BIT_INDEX_SHIFT = 3,
    DOBJ_PART_BIT_INDEX_MASK = 7,
    DOBJ_PART_BIT_LOW_MASK = 0x01U,
    DOBJ_TRACE_REMAP_PAIR_STRIDE = 2,
    DOBJ_TRACE_PART_INHERIT_PRIORITY = 1,
    DOBJ_TRACE_PART_MIN_PRIORITY = 2,
    DOBJ_TRACE_NO_HIT_AXIS = -1,
    DOBJ_PART_QUAT_LANE_COUNT = 4
};

#endif /* DOBJ_CORE_C_DECLS */

#if !defined(DOBJ_CORE_C_PIECE) || DOBJ_CORE_C_PIECE == 1
uint16_t xanimDefaultPartRemapHandle = 0;

/* Sources: CoDUOMP.exe 0x00493840 and coduo_lnxded 0x080c5338.
 * Name: exact same-version Mac symbol DObjInit. */
void DObjInit(void)
{
    /* Not a char array: retail Com_Restart 0x0043d2a0 inlines this body in a
     * /GS unit without a security cookie. */
    int defaultTraceRemap[DOBJ_DEFAULT_TRACE_REMAP_STORAGE_BYTES / sizeof(int)];

    Com_Memset(defaultTraceRemap, 0, DOBJ_DEFAULT_TRACE_REMAP_STORAGE_BYTES);
    xanimDefaultPartRemapHandle =
        SL_GetStringOfLen((const char *)defaultTraceRemap, 0,
                                 DOBJ_DEFAULT_TRACE_REMAP_PAYLOAD_SIZE,
                                 DOBJ_DEFAULT_TRACE_REMAP_STRING_TYPE);
}

/* Sources: CoDUOMP.exe 0x00493870 and coduo_lnxded 0x080c5384.
 * Name: exact same-version Mac symbol DObjShutdown. */
void DObjShutdown(void)
{
    if (xanimDefaultPartRemapHandle != 0) {
        SL_RemoveRefToStringOfLen(xanimDefaultPartRemapHandle,
                                  DOBJ_DEFAULT_TRACE_REMAP_PAYLOAD_SIZE);
        xanimDefaultPartRemapHandle = 0;
    }
}
#endif

#if !defined(DOBJ_CORE_C_PIECE) || DOBJ_CORE_C_PIECE == 2
/* Sources: CoDUOMP.exe 0x00493d50..0x00493ef2 and coduo_lnxded
 * 0x080c5608..0x080c5832. Name: exact same-version Mac symbol DObjCreateDuplicateParts. */
void DObjCreateDuplicateParts(DObj *state)
{
    int32_t childIndex;
    int32_t partBase;
    XModel *model;
    int32_t remapTarget;
    int32_t localPart;
    int32_t partNameCount;
    const XModelPartNameTable *partNameTable;
    const uint16_t *partNames;
    uint8_t *remap;
    uint32_t remapOffset;
    uint8_t remappedRootPart;
    int32_t remapSource;

    /* 0x00493d5b: two bytes per bone, the 16-byte part mask and the
     * terminator; alloca supplies only its own dword rounding.  The
     * coduo_lnxded body 0x080c5608 declares its locals in this order. */
    remap = (uint8_t *)alloca(state->boneCount * 2 + DOBJ_PART_REMAP_PREFIX_SIZE + 1);

    Com_Memset(remap, 0, DOBJ_PART_REMAP_PREFIX_SIZE);

    partBase = XModelNumBones(state->models[0]);
    remapOffset = DOBJ_PART_REMAP_PREFIX_SIZE;

    /* coduo_lnxded 0x080c57bc advances childIndex before adding the model's
     * bone count: both are the loop increment, reached by the continue. */
    for (childIndex = 1; childIndex < state->modelCount; ++childIndex, partBase += XModelNumBones(model)) {
        model = state->models[childIndex];
        if (state->modelParentPartIndices[childIndex] != DOBJ_CHILD_PARENT_NONE) {
            continue;
        }

        partNameTable = model->info->parts->data.xmodelParts->partNameTableSlot->partNameTable;
        partNames = partNameTable->handles;
        partNameCount = partNameTable->count;
        remappedRootPart = 0;
        remapTarget = DOBJ_REMAP_TARGET_UNSET;

        for (localPart = 0; localPart < partNameCount; ++localPart) {
            /* 0x00493dfd forms localPart + partBase only after the
             * lookup call returns. */
            remapTarget = DObjGetBoneIndexInternal(state, partNames[localPart]);
            remapSource = localPart + partBase;
            if (remapTarget != remapSource) {
                if (!localPart) {
                    remappedRootPart = 1;
                }

                remap[remapOffset] = (uint8_t)(remapSource + 1);
                remap[remapSource >> 3] = (uint8_t)(remap[remapSource >> 3] | (1U << (remapSource & 7)));
                ++remapOffset;
                remap[remapOffset] = (uint8_t)(remapTarget + 1);
                ++remapOffset;
            }
        }

        if (!remappedRootPart) {
            Com_Printf("WARNING: Attempting to meld model, but root part "
                       "'%s' of model '%s' not found in model '%s' or any "
                       "of its descendants\n",
                       SL_ConvertToString(partNames[0]),
                       model->name, state->models[0]->name);
        }
    }

    if (remapOffset > DOBJ_PART_REMAP_PREFIX_SIZE) {
        remap[remapOffset] = 0;
        ++remapOffset;
        state->tracePartRemapHandle =
            SL_GetStringOfLen((const char *)remap, 0, remapOffset,
                              DOBJ_DEFAULT_TRACE_REMAP_STRING_TYPE);
    } else {
        state->tracePartRemapHandle = xanimDefaultPartRemapHandle;
    }
}

/* Sources: CoDUOMP.exe 0x00493f00..0x0049406c and coduo_lnxded
 * 0x080c5832..0x080c5a16.  The shared interface is non-const because a
 * missing trace-remap table is built and attached on demand.  Retail
 * (boneIndex in ECX) has no NULL or bone-range test and walks back through
 * the model list without a lower bound. */
void DObjGetHierarchyBits(DObj *obj, int32_t boneIndex, uint32_t *partBits)
{
    int numModels;
    const char *duplicatePartBits;
    const XModelPartsData *modelParts;
    const uint8_t *parentList;
    int localBoneCount[DOBJ_MAX_MODELS];
    int localBoneIndex;
    int numBones;
    int j;
    const uint8_t *pos;

    partBits[0] = 0;
    partBits[1] = 0;
    partBits[2] = 0;
    partBits[3] = 0;

    numModels = obj->modelCount;
    if (!obj->tracePartRemapHandle)
        DObjCreateDuplicateParts(obj);
    duplicatePartBits = SL_ConvertToString(obj->tracePartRemapHandle);

    j = 0;
    localBoneCount[0] = 0;
    while (1) {
        modelParts = obj->models[j]->info->parts->data.xmodelParts;
        numBones = modelParts->partNameTableSlot->partNameTable->count + localBoneCount[j];
        if (numBones > boneIndex)
            break;
        if (++j == numModels)
            return;
        localBoneCount[j] = numBones;
    }
    parentList = modelParts->partNameTableSlot->parentPartDeltas;

    while (1) {
        localBoneIndex = boneIndex - localBoneCount[j];
        while (1) {
            ((char *)partBits)[boneIndex >> 3] |= 1 << (boneIndex & 7);
            if (!(duplicatePartBits[boneIndex >> 3] & (1 << (boneIndex & 7)))) {
                /* Linux 0x080c5965 keeps the non-root index in numBones. */
                numBones = localBoneIndex - modelParts->rootPartCount;
                if (numBones >= 0)
                    break;
                boneIndex = obj->modelParentPartIndices[j];
                if (boneIndex == DOBJ_CHILD_PARENT_NONE)
                    return;
            } else {
                for (pos = (const uint8_t *)duplicatePartBits + DOBJ_PART_REMAP_PREFIX_SIZE; boneIndex != pos[0] - 1; pos += 2)
                    ;
                boneIndex = pos[1] - 1;
            }
            do {
                j--;
                localBoneIndex = boneIndex - localBoneCount[j];
            } while (localBoneIndex < 0);
            modelParts = obj->models[j]->info->parts->data.xmodelParts;
            parentList = modelParts->partNameTableSlot->parentPartDeltas;
        }
        boneIndex -= parentList[numBones];
    }
}

/* Sources: CoDUOMP.exe 0x00494070..0x004941da and coduo_lnxded
 * 0x080c5a16..0x080c5c08.  Name: same-version Mac symbol
 * DObjCompleteHierarchyBits.  The skip test is retail's `!byte & bit`
 * (0x00494151..0x00494159): it skips a bone only when its whole byte is
 * clear and the bone is the byte's lowest bit, apparently an original
 * operator-precedence slip for `!(byte & bit)`; every other bone, set or
 * not, propagates to its parent. */
void DObjCompleteHierarchyBits(DObj *obj, uint32_t *partBits)
{
    /* coduo_lnxded 0x080c5a16 declares these locals in this order; it keeps
     * the start of the duplicate pairs in its own local and reuses numBones
     * for the parent index. */
    int numModels;
    int j;
    const XModelPartsData *modelParts;
    const uint8_t *duplicatePairs;
    const uint8_t *parentList;
    int localBoneIndex;
    const uint8_t *pos;
    int numBones;
    int localBoneCount[DOBJ_MAX_MODELS];
    const char *duplicatePartBits;
    int boneIndex;
    int bit;

    boneIndex = obj->boneCount - 1;
    numModels = obj->modelCount;
    if (!obj->tracePartRemapHandle)
        DObjCreateDuplicateParts(obj);
    duplicatePartBits = SL_ConvertToString(obj->tracePartRemapHandle);
    duplicatePairs = (const uint8_t *)duplicatePartBits + DOBJ_PART_REMAP_PREFIX_SIZE;
    pos = duplicatePairs;

    localBoneCount[0] = 0;
    j = 0;
    while (1) {
        modelParts = obj->models[j]->info->parts->data.xmodelParts;
        numBones = modelParts->partNameTableSlot->partNameTable->count + localBoneCount[j];
        if (numBones > boneIndex)
            break;
        j++;
        localBoneCount[j] = numBones;
    }
    parentList = modelParts->partNameTableSlot->parentPartDeltas;

    while (1) {
        localBoneIndex = boneIndex - localBoneCount[j];
        if (localBoneIndex < 0) {
            j--;
            if (j < 0)
                return;
            modelParts = obj->models[j]->info->parts->data.xmodelParts;
            parentList = modelParts->partNameTableSlot->parentPartDeltas;
            continue;
        }
        bit = 1 << (boneIndex & 7);
        if (!((char *)partBits)[boneIndex >> 3] & bit) {
            boneIndex--;
            continue;
        }
        if (!(duplicatePartBits[boneIndex >> 3] & bit)) {
            numBones = localBoneIndex - modelParts->rootPartCount;
            if (numBones >= 0) {
                numBones = boneIndex - parentList[numBones];
            } else {
                numBones = obj->modelParentPartIndices[j];
                if (numBones == DOBJ_CHILD_PARENT_NONE) {
                    boneIndex--;
                    continue;
                }
            }
        } else {
            for (pos = duplicatePairs; boneIndex != pos[0] - 1; pos += 2)
                ;
            numBones = pos[1] - 1;
        }
        ((char *)partBits)[numBones >> 3] |= 1 << (numBones & 7);
        boneIndex--;
    }
}
#endif

#if !defined(DOBJ_CORE_C_PIECE) || DOBJ_CORE_C_PIECE == 3
/* Sources: CoDUOMP.exe 0x00494240..0x00494952 and coduo_lnxded
 * 0x080c5c96..0x080c665c. */
void DObjCalcSkel(DObj *obj, const uint32_t *partBits)
{
    /* coduo_lnxded 0x080c5c96 declares these locals in this order, computes
     * the bone byte and bit once per bone, and reuses i as the bone
     * counter.  The rotation cursor it advances in the first pass has no
     * reader. */
    DObjSkelMat *mat;
    DObjAnimMat *animMat;
    int i;
    int modelIndex;
    XModelPartsData *parts;
    const uint8_t *parentDelta;
    uint8_t parentIndex;
    DObjSkelMat *parentMat;
    DObjSkelMat *mats;
    DObjAnimMat *animMats;
    const vec3_t *trans;
    int calcBits[DOBJ_PART_BITSET_WORD_COUNT];
    int ignoreBits[DOBJ_PART_BITSET_WORD_COUNT];
    int skipBits[DOBJ_PART_BITSET_WORD_COUNT];
    const struct xanim_int16_vec4_s *quats;
    int boneIndex;
    int byteIndex;
    int bit;
    int numModels;
    const XModelPartNameTableSlot *partNameTableSlot;
    const uint8_t *duplicatePart;
    DObjAnimMat *srcAnimMat;
    DObjSkelMat *srcMat;
    const uint8_t *duplicatePairs;
    int duplicateIndex;
    dobj_eval_storage_t *skel;
    uint8_t bFinished;
    const DObjTracePartRemap *duplicateParts;

    skel = obj->evaluationStorage;
    bFinished = 1;
    for (i = 0; i < DOBJ_PART_BITSET_WORD_COUNT; ++i) {
        ignoreBits[i] = ~partBits[i] | skel->blockedPartBits[i];
        if (~ignoreBits[i])
            bFinished = 0;
    }
    if (bFinished)
        return;

    if (!obj->tracePartRemapHandle)
        DObjCreateDuplicateParts(obj);
    duplicateParts = (const DObjTracePartRemap *)SL_ConvertToString(obj->tracePartRemapHandle);
    duplicatePairs = duplicateParts->duplicatePairs;
    duplicatePart = duplicatePairs;

    for (i = 0; i < DOBJ_PART_BITSET_WORD_COUNT; ++i) {
        skel->blockedPartBits[i] |= partBits[i];
        calcBits[i] = ~ignoreBits[i] & skel->controlPartBits[i];
        skipBits[i] = ((const int *)duplicateParts->sourcePartBits)[i] | calcBits[i] | ignoreBits[i];
    }
    duplicatePart = duplicatePairs;
    for (i = 0; i < DOBJ_PART_BITSET_WORD_COUNT; ++i)
        calcBits[i] |= ~skipBits[i];

    numModels = obj->modelCount;
    mats = skel->matrices;
    animMats = (DObjAnimMat *)&mats[obj->boneCount];
    animMat = animMats;
    boneIndex = 0;
    for (modelIndex = 0; modelIndex < numModels; ++modelIndex) {
        parts = obj->models[modelIndex]->info->parts->data.xmodelParts;
        parentIndex = obj->modelParentPartIndices[modelIndex];
        if (parentIndex == DOBJ_CHILD_PARENT_NONE) {
            for (i = parts->rootPartCount; i; --i) {
                byteIndex = boneIndex >> 3;
                bit = 1 << (boneIndex & 7);
                if (!(((const char *)calcBits)[byteIndex] & bit) && boneIndex == duplicatePart[0] - 1) {
                    duplicatePart += 2;
                    if (!(((const char *)ignoreBits)[byteIndex] & bit)) {
                        duplicateIndex = duplicatePart[-1] - 1;
                        srcAnimMat = &animMats[duplicateIndex];
                        Vector4Copy(srcAnimMat->quat, animMat->quat);
                    }
                }
                ++animMat;
                ++boneIndex;
            }
        } else {
            srcAnimMat = &animMats[parentIndex];
            for (i = parts->rootPartCount; i; --i) {
                byteIndex = boneIndex >> 3;
                bit = 1 << (boneIndex & 7);
                if (!(((const char *)skipBits)[byteIndex] & bit))
                    DObjQuatMultiplyIntoFirst(animMat->quat, srcAnimMat->quat);
                else if (((const char *)calcBits)[byteIndex] & bit)
                    DObjQuatMultiplyIntoSecond(srcAnimMat->quat, animMat->quat);
                ++animMat;
                ++boneIndex;
            }
        }

        quats = parts->baseRotations;
        partNameTableSlot = parts->partNameTableSlot;
        parentDelta = partNameTableSlot->parentPartDeltas;
        for (i = partNameTableSlot->partNameTable->count - parts->rootPartCount; i; --i) {
            byteIndex = boneIndex >> 3;
            bit = 1 << (boneIndex & 7);
            if (!(((const char *)skipBits)[byteIndex] & bit))
                DObjQuatMultiplyIntoFirst(animMat->quat, animMat[-*parentDelta].quat);
            else if (((const char *)calcBits)[byteIndex] & bit)
                DObjQuatMultiplyIntoSecond(animMat[-*parentDelta].quat, animMat->quat);
            else if (boneIndex == duplicatePart[0] - 1) {
                duplicatePart += 2;
                if (!(((const char *)ignoreBits)[byteIndex] & bit)) {
                    duplicateIndex = duplicatePart[-1] - 1;
                    srcAnimMat = &animMats[duplicateIndex];
                    Vector4Copy(srcAnimMat->quat, animMat->quat);
                }
            }
            ++animMat;
            ++parentDelta;
            ++boneIndex;
            ++quats;
        }
    }

    duplicatePart = duplicatePairs;
    animMat = animMats;
    mat = mats;
    boneIndex = 0;
    for (modelIndex = 0; modelIndex < numModels; ++modelIndex) {
        parts = obj->models[modelIndex]->info->parts->data.xmodelParts;
        parentIndex = obj->modelParentPartIndices[modelIndex];
        if (parentIndex == DOBJ_CHILD_PARENT_NONE) {
            for (i = parts->rootPartCount; i; --i) {
                byteIndex = boneIndex >> 3;
                bit = 1 << (boneIndex & 7);
                if (((const char *)calcBits)[byteIndex] & bit) {
                    DObjQuatToMatrix43(animMat->quat, mat);
                    VectorCopy(animMat->translation, mat->origin);
                    mat->origin[3] = 0.0f;
                } else if (boneIndex == duplicatePart[0] - 1) {
                    duplicatePart += 2;
                    if (!(((const char *)ignoreBits)[byteIndex] & bit)) {
                        duplicateIndex = duplicatePart[-1] - 1;
                        srcAnimMat = &animMats[duplicateIndex];
                        srcMat = &mats[duplicateIndex];
                        VectorCopy(srcAnimMat->translation, animMat->translation);
                        *mat = *srcMat;
                    }
                }
                ++animMat;
                ++mat;
                ++boneIndex;
            }
        } else {
            parentMat = &mats[parentIndex];
            for (i = parts->rootPartCount; i; --i) {
                byteIndex = boneIndex >> 3;
                bit = 1 << (boneIndex & 7);
                if (((const char *)calcBits)[byteIndex] & bit) {
                    DObjQuatToMatrix43(animMat->quat, mat);
                    DObjMatrixTransformVector43InPlace(animMat->translation, parentMat);
                    VectorCopy(animMat->translation, mat->origin);
                    mat->origin[3] = 0.0f;
                }
                ++animMat;
                ++mat;
                ++boneIndex;
            }
        }

        trans = parts->baseTranslations;
        partNameTableSlot = parts->partNameTableSlot;
        parentDelta = partNameTableSlot->parentPartDeltas;
        for (i = partNameTableSlot->partNameTable->count - parts->rootPartCount; i; --i) {
            byteIndex = boneIndex >> 3;
            bit = 1 << (boneIndex & 7);
            if (((const char *)calcBits)[byteIndex] & bit) {
                DObjQuatToMatrix43(animMat->quat, mat);
                VectorAdd(*trans, animMat->translation, animMat->translation);
                DObjMatrixTransformVector43InPlace(animMat->translation, &mat[-*parentDelta]);
                VectorCopy(animMat->translation, mat->origin);
                mat->origin[3] = 0.0f;
            } else if (boneIndex == duplicatePart[0] - 1) {
                duplicatePart += 2;
                if (!(((const char *)ignoreBits)[byteIndex] & bit)) {
                    duplicateIndex = duplicatePart[-1] - 1;
                    srcAnimMat = &animMats[duplicateIndex];
                    srcMat = &mats[duplicateIndex];
                    VectorCopy(srcAnimMat->translation, animMat->translation);
                    *mat = *srcMat;
                }
            }
            ++animMat;
            ++mat;
            ++trans;
            ++parentDelta;
            ++boneIndex;
        }
    }
}
#endif

#if !defined(DOBJ_CORE_C_PIECE) || DOBJ_CORE_C_PIECE == 4
/* Sources: CoDUOMP.exe 0x00494970..0x00494b98 and coduo_lnxded
 * 0x080c667a..0x080c6962.  Name: exact same-version Mac symbol DObjCreate.
 * Windows computes strlen + 1 at the call site and invokes
 * SL_FindStringOfLen; Linux invokes SL_FindString, whose complete body at
 * 0x080a47e8 computes the same length and forwards to SL_FindStringOfLen.
 * The common spelling below therefore preserves both original paths. */
void DObjCreate(const DObjModel *models,
                uint16_t modelCount,
                XAnimTree *runtimeTree,
                DObj *state,
                uint16_t gameId)
{
    int childCount;
    int partCount;
    int nextPartCount;
    int modelIndex;
    int parent;
    int localPart;
    int size;
    uint8_t generation;
    uint8_t *generationSlot;
    uint16_t tagHandle;
    const char *tagName;
    XModel *model;
    const DObjModel *dobjModel;

    /* Retail 0x494970 has no model-count bound and no bone-count sign
     * check; both are absent here to reproduce its unbounded form. */
    state->runtimeTree = runtimeTree;
    state->evaluationStorage = 0;
    state->skeletonCacheKey = 0;
    state->rootHandle = gameId;
    state->tracePartRemapHandle = 0;
    state->collisionSkipModelMask = 0;

    if (runtimeTree) {
        int tableOffset;
        int tableStride;

        /* coduo_lnxded 0x080c66d8 keeps the offset and stride in their own
         * locals, stores the table straight to the field and addresses the
         * generation byte from the field.  Retail 0x00494999 also keeps both
         * terms as separate values (lea eax,[edi+edi+0xc]; add ebx,eax;
         * lea eax,[ebx+ebp]); MSVC folds the offset into the final lea
         * unless an operand is redefined between the locals and their use,
         * so size is read again here (no code: the reload is CSE'd). */
        size = runtimeTree->sourceTree->nodeCount;
        tableOffset = size * sizeof(runtimeTree->poolNodeHandles[0]) + offsetof(XAnimTree, poolNodeHandles);
        tableStride = size * 3 + 1;
        size = runtimeTree->sourceTree->nodeCount;
        state->partRemapTable = (uint8_t *)runtimeTree + tableOffset + runtimeTree->partRemapTableSelector * tableStride;
        generationSlot = &state->partRemapTable[size * 2];
        generation = *generationSlot + 1;
        if (!generation) {
            generation = 1;
            Com_Memset(generationSlot + 1, 0, size);
        }
        *generationSlot = generation;
        runtimeTree->partRemapTableSelector = 1 - runtimeTree->partRemapTableSelector;
    } else {
        state->partRemapTable = 0;
    }

    childCount = 0;
    partCount = 0;
    /* coduo_lnxded 0x080c678a walks a local copy of the model list. */
    dobjModel = models;
    for (modelIndex = 0; modelIndex < modelCount; modelIndex++, dobjModel++) {
        model = dobjModel->model;
        state->models[childCount] = model;
        state->modelParentPartIndices[childCount] = DOBJ_CHILD_PARENT_NONE;
        state->modelIndices[childCount] = dobjModel->modelIndex;
        state->modelPartBaseIndices[childCount] = partCount;
        if (dobjModel->ignoreCollision) {
            state->collisionSkipModelMask |= 1 << modelIndex;
        }

        if (modelIndex) {
            tagName = dobjModel->tagName;
            if (tagName && tagName[0]) {
                tagHandle = SL_FindString(tagName);
                if (tagHandle) {
                    for (parent = 0; parent < childCount; parent++) {
                        localPart = XModelGetBoneIndex(state->models[parent], tagHandle);
                        if (localPart >= 0) {
                            state->modelParentPartIndices[childCount] = state->modelPartBaseIndices[parent] + localPart;
                            goto foundParent;
                        }
                    }
                }
                Com_Printf("WARNING: Part '%s' not found in model '%s' or any of its descendants\n",
                           tagName, state->models[0]->name);
                continue;
            }
        }

foundParent:
        nextPartCount = partCount + XModelNumBones(model);
        if (nextPartCount >= DOBJ_MAX_BONES) {
            Com_Error(ERR_DROP, "\x15" "dobj for xmodel '%s' has more than %d bones",
                      state->models[0]->name, DOBJ_MAX_BONE_INDEX);
            break;
        }
        partCount = nextPartCount;
        childCount++;
    }

    state->modelCount = childCount;
    state->boneCount = partCount;
}

/* Sources: CoDUOMP.exe 0x00494ba0..0x00494c40 and coduo_lnxded
 * 0x080c6962..0x080c6a24.  Name: exact same-version Mac symbol DObjFree. */
void DObjFree(DObj *state, qboolean releaseRuntimeTree)
{
    XAnimTree *runtimeTree;

    runtimeTree = state->runtimeTree;
    if (runtimeTree) {
        if (releaseRuntimeTree) {
            XAnimClearTree(runtimeTree);
        }
        runtimeTree->partRemapTableSelector =
            state->partRemapTable != (uint8_t *)&runtimeTree->poolNodeHandles[runtimeTree->sourceTree->nodeCount];
        state->partRemapTable = 0;
        state->runtimeTree = 0;
    }

    if (state->tracePartRemapHandle) {
        if (state->tracePartRemapHandle != xanimDefaultPartRemapHandle) {
            SL_RemoveRefToStringOfLen(state->tracePartRemapHandle,
                strlen(SL_ConvertToString(state->tracePartRemapHandle) + DOBJ_PART_REMAP_PREFIX_SIZE)
                + DOBJ_PART_REMAP_PREFIX_SIZE + 1);
        }
        state->tracePartRemapHandle = 0;
    }
}
#endif

#if !defined(DOBJ_CORE_C_PIECE) || DOBJ_CORE_C_PIECE == 5
/* Source: CoDUOMP.exe 0x00495240..0x0049590c; coduo_lnxded
 * 0x080c7394..0x080c7be7.  Name: Mac DObjTraceline (Mac SV_PointTraceToEntity
 * calls it in the part-state arm, DObjGeomTraceline in the model-bounds arm). The collision flow matches the Linux engine function, whose
 * unoptimised body gives the local declaration order, the
 * once-only hit axis/sign initialisation and the statement nesting.  Linux
 * rounds the sphere-test square root to float; retail keeps it on the x87
 * stack through the compare (`fsqrt; fsubr t` at 0x004955cc). The float
 * argument calls VC7.1 <math.h>'s C++ sqrt(float), whose inline bodies
 * sqrtf and sqrt(float) retail emits at the start of this unit (0x00493820,
 * 0x00493830). */
void DObjTraceline(const DObj *obj, const vec3_t start,
                    const vec3_t end, const uint8_t *partState,
                    dobj_trace_result_t *trace)
{
    vec3_t delta;
    float invLenSq;
    XModelPartsData *modelParts;
    float dist;
    int32_t numBones;
    DObjSkelMat *basePose;
    vec3_t center;
    vec3_t startToCenter;
    vec3_t endToCenter;
    float t;
    vec3_t nearest;
    float radiusDelta;
    vec3_t localStart;
    vec3_t localEnd;
    float enter;
    float exit;
    float startDist;
    float endDist;
    float denom;
    int32_t axis;
    const float *bounds;
    uint8_t startInside;
    uint8_t endInside;
    float sign;
    int32_t localPart;
    float hitSign;
    int32_t hitAxis;
    int32_t globalPart;
    dobj_eval_storage_t *skel;
    int32_t modelIndex;
    uint32_t bestPriority;
    uint32_t partPriority;
    const XModelPartNameTable *partNameTable;
    const uint8_t *duplicatePart;
    const XModelPartColl *part;
    uint32_t modelSkipped;
    uint8_t parentIndex;
    uint16_t partStateIndex;
    uint16_t remappedPartStateIndices[DOBJ_MAX_BONES];

    /* Parenthesised float expressions are code-free c1 nodes. Their count
     * ahead of the inlined centre transforms sets those lane orders (the bare
     * VectorSubtract macro changes them); a node on the delta[2] lane delays
     * its `fst` past the basePose `lea` (retail 0x00495293), so the third
     * node is the parenthesised squared length. The
     * parenthesised quotient is a fourth head node: with it the
     * partStateIndices address temp numbers one later, which makes localPart
     * the base of retail's `movzx cx,[ebx+eax]` (0x00495387). */
    delta[0] = (end[0] - start[0]);
    delta[1] = (end[1] - start[1]);
    delta[2] = end[2] - start[2];
    invLenSq = (1.0f / (DotProduct(delta, delta)));
    basePose = DObjGetMatrixArray(obj, 0);

    trace->surfaceFlags = 0;
    trace->startsolid = 0;
    trace->allsolid = 0;
    trace->hitPartNameHandle = 0;
    trace->hitPartStateIndex = 0;
    VectorClear(trace->normal);

    bestPriority = DOBJ_TRACE_PART_MIN_PRIORITY;
    /* coduo_lnxded 0x080c744f reads the evaluation storage into a local it
     * never uses. */
    skel = obj->evaluationStorage;
    duplicatePart = ((const DObjTracePartRemap *)SL_ConvertToString(obj->tracePartRemapHandle))->duplicatePairs;
    globalPart = 0;
    hitAxis = DOBJ_TRACE_NO_HIT_AXIS;
    hitSign = 0.0f;
    for (modelIndex = 0; modelIndex < obj->modelCount; ++modelIndex) {
        modelParts = obj->models[modelIndex]->info->parts->data.xmodelParts;
        partNameTable = modelParts->partNameTableSlot->partNameTable;
        numBones = partNameTable->count;
        modelSkipped = (1 << modelIndex) & obj->collisionSkipModelMask;
        for (localPart = 0; localPart < numBones; ++localPart, ++basePose, ++globalPart) {
            partStateIndex = modelParts->partStateIndices[localPart];
            partPriority = partState[partStateIndex];
            if (globalPart == duplicatePart[0] - 1) {
                duplicatePart += 2;
                if (partPriority == DOBJ_TRACE_PART_INHERIT_PRIORITY) {
                    partStateIndex = remappedPartStateIndices[duplicatePart[-1] - 1];
                    partPriority = partState[partStateIndex];
                }
            } else if (partPriority == DOBJ_TRACE_PART_INHERIT_PRIORITY) {
                if (localPart < modelParts->rootPartCount) {
                    parentIndex = obj->modelParentPartIndices[modelIndex];
                    /* An if/else rather than an int-typed conditional, whose
                     * conversion node would number the inlined centre
                     * transform one later and flip its lanes (0x00495462..). coduo_lnxded 0x080c75cb..0x080c75f5
                     * stores both arms to a 16-bit temporary first (an egcs
                     * conditional-expression shape). */
                    if (parentIndex != DOBJ_CHILD_PARENT_NONE)
                        partStateIndex = remappedPartStateIndices[parentIndex];
                    else
                        partStateIndex = 0;
                } else {
                    partStateIndex = remappedPartStateIndices[globalPart - modelParts->partNameTableSlot->parentPartDeltas[localPart - modelParts->rootPartCount]];
                }
                partPriority = partState[partStateIndex];
            }
            remappedPartStateIndices[globalPart] = partStateIndex;
            if (modelSkipped)
                continue;

            part = &modelParts->partCollisions[localPart];
            if (part->radiusSq == 0.0f)
                continue;
            if (bestPriority > partPriority)
                continue;

            DObjMatrixTransformVector43(part->center, basePose, center);
            VectorSubtract(start, center, startToCenter);
            t = -DotProduct(startToCenter, delta) * invLenSq;
            if (t < 1.0f) {
                if (t > 0.0f) {
                    VectorMA(startToCenter, t, delta, nearest);
                    dist = DotProduct(nearest, nearest);
                } else {
                    dist = DotProduct(startToCenter, startToCenter);
                }
            } else {
                VectorSubtract(end, center, endToCenter);
                dist = DotProduct(endToCenter, endToCenter);
            }
            radiusDelta = part->radiusSq - dist;
            if (radiusDelta <= 0.0f)
                continue;
            if (bestPriority == partPriority && t - sqrt(radiusDelta * invLenSq) >= trace->fraction)
                continue;

            DObjMatrixInverseTransformVector43(start, basePose, localStart);
            DObjMatrixInverseTransformVector43(end, basePose, localEnd);
            enter = 0.0f;
            exit = trace->fraction;
            startInside = 1;
            endInside = 1;
            sign = -1.0f;
            bounds = part->mins;
            for (;;) {
                for (axis = 0; axis < 3; ++axis) {
                    startDist = (localStart[axis] - bounds[axis]) * sign;
                    endDist = (localEnd[axis] - bounds[axis]) * sign;
                    if (startDist > 0.0f) {
                        if (endDist > 0.0f)
                            goto nextPart;
                        startInside = 0;
                        denom = startDist - endDist;
                        if (startDist > enter * denom) {
                            enter = startDist / denom;
                            if (enter >= exit)
                                goto nextPart;
                            hitSign = sign;
                            hitAxis = axis;
                        }
                    } else if (endDist > 0.0f) {
                        endInside = 0;
                        denom = startDist - endDist;
                        if (startDist > exit * denom) {
                            exit = startDist / denom;
                            if (enter >= exit)
                                goto nextPart;
                        }
                    }
                }
                if (sign == 1.0f)
                    break;
                sign = 1.0f;
                bounds += 3;
            }

            if (startInside) {
                trace->startsolid = 1;
                if (!endInside)
                    continue;
                trace->allsolid = 1;
                trace->fraction = 0.0f;
                trace->hitPartNameHandle = partNameTable->handles[localPart];
                trace->hitPartStateIndex = partStateIndex;
                VectorClear(trace->normal);
                return;
            }

            if (bestPriority == partPriority) {
                if (enter >= trace->fraction)
                    continue;
            } else {
                bestPriority = partPriority;
            }
            trace->fraction = enter;
            trace->hitPartNameHandle = partNameTable->handles[localPart];
            trace->hitPartStateIndex = partStateIndex;
            trace->normal[0] = basePose->axis[hitAxis][0] * hitSign;
            trace->normal[1] = basePose->axis[hitAxis][1] * hitSign;
            trace->normal[2] = basePose->axis[hitAxis][2] * hitSign;
nextPart:;
        }
    }
}

/* Sources: CoDUOMP.exe 0x00495910..0x004959ec and coduo_lnxded
 * 0x080c7be8..0x080c7d10. Name: Mac DObjGeomTraceline. */
void DObjGeomTraceline(const DObj *state, const vec3_t start,
                         const vec3_t end,
                         int32_t contentMask,
                         dobj_trace_result_t *trace)
{
    DObjSkelMat *basePose;
    trace_t traceState;
    int32_t childIndex;

    basePose = DObjGetMatrixArray(state, 0);

    trace->hitPartNameHandle = 0;
    trace->hitPartStateIndex = 0;
    trace->startsolid = 0;
    trace->allsolid = 0;

    traceState.fraction = trace->fraction;
    traceState.surfaceFlags = 0;
    traceState.normal[2] = 0.0f;
    traceState.normal[1] = 0.0f;
    traceState.normal[0] = 0.0f;

    for (childIndex = 0; childIndex < state->modelCount;
         ++childIndex) {
        XModel *model;
        const XModelPartNameTable *partNames;
        int32_t hitPart;

        model = state->models[childIndex];
        partNames = model->info->parts->data.xmodelParts->partNameTableSlot->partNameTable;
        hitPart =
            XModelTraceLine(model, &traceState, basePose, start, end,
                            contentMask);
        if (hitPart >= 0) {
            trace->hitPartNameHandle = partNames->handles[hitPart];
        }

        basePose += partNames->count;
    }

    trace->fraction = traceState.fraction;
    trace->surfaceFlags = traceState.surfaceFlags;
    trace->normal[0] = traceState.normal[0];
    trace->normal[1] = traceState.normal[1];
    trace->normal[2] = traceState.normal[2];
}
#endif
