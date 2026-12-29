#ifndef DOBJ_MODEL_QUERIES_C_DECLS
#define DOBJ_MODEL_QUERIES_C_DECLS
#include "animation_private.h"
#endif /* DOBJ_MODEL_QUERIES_C_DECLS */

#if !defined(DOBJ_MODEL_QUERIES_C_PIECE) || DOBJ_MODEL_QUERIES_C_PIECE == 1
/* Sources: CoDUOMP.exe 0x00494960 and coduo_lnxded 0x080c665c.
 * Both bodies use the complete model index in the byte-offset calculation;
 * the former client uint8_t declaration was narrower than the machine ABI.
 * Name: exact same-version Mac symbol DObjGetMatrixArray. */
DObjSkelMat *DObjGetMatrixArray(const DObj *obj, int32_t modelIndex)
{
    return &obj->evaluationStorage->matrices[obj->modelPartBaseIndices[modelIndex]];
}
#endif

#if !defined(DOBJ_MODEL_QUERIES_C_PIECE) || DOBJ_MODEL_QUERIES_C_PIECE == 2
/* Sources: CoDUOMP.exe 0x00494d40 and coduo_lnxded 0x080c6b72.
 * Name: exact same-version Mac symbol DObjGetBoneInfo. */
void DObjGetBoneInfo(const DObj *obj, XModelPartColl **partCollisions)
{
    int32_t modelIndex;

    for (modelIndex = 0; modelIndex < obj->modelCount;
         ++modelIndex) {
        const XModelPartsData *parts =
            obj->models[modelIndex]->info->parts->data.xmodelParts;
        int32_t partCount = XModelNumBones(obj->models[modelIndex]);
        int32_t partIndex;

        for (partIndex = 0; partIndex < partCount; ++partIndex, ++partCollisions) {
            *partCollisions = &parts->partCollisions[partIndex];
        }
    }
}
#endif

#if !defined(DOBJ_MODEL_QUERIES_C_PIECE) || DOBJ_MODEL_QUERIES_C_PIECE == 3
/* Sources: CoDUOMP.exe 0x00495160 and coduo_lnxded 0x080c71e6.
 * The Windows body inlines XModelBad's default-model comparison while Linux
 * calls it; the reverse scan and returned qboolean are otherwise identical.
 * Name: exact same-version Mac symbol DObjBad. */
qboolean DObjBad(const DObj *obj)
{
    int32_t modelIndex;

    for (modelIndex = obj->modelCount - 1; modelIndex >= 0;

         --modelIndex) {
        if (XModelBad(obj->models[modelIndex]) != qfalse) {
            return qtrue;
        }
    }

    return qfalse;
}
#endif
