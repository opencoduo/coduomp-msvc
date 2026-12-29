#include "server_dobj.h"

#include "qcommon/qcommon_runtime_types.h"
#include "animation/xanim.h"
#include "animation/xanim_eval.h"
#include "qcommon/hunk.h"

#include <stddef.h>

extern cvar_t *com_developer;

void Com_Printf(const char *format, ...);

/* Source: CoDUOMP.exe 0x0045cee0..0x0045cf20.
 * Name: exact same-module Mac symbol SV_DObjDumpInfo. */
void SV_DObjDumpInfo(int32_t entityNum)
{
    DObj *obj;

    if (com_developer->integer == 0) {
        return;
    }

    obj = Com_GetServerDObj(entityNum);
    if (obj == NULL) {
        Com_Printf("no model.\n");
    } else {
        DObjDumpInfo(obj);
    }
}

/* Source: CoDUOMP.exe 0x0045cf30..0x0045cfd7.
 * Name: exact same-module Mac symbol SV_DObjCreateSkelForBone. */
qboolean SV_DObjCreateSkelForBone(int32_t entityNum, int32_t boneIndex)
{
    DObj *obj = Com_GetServerDObj(entityNum);
    int32_t size;
    dobj_eval_storage_t *storage;
    if (DObjSkelExists(obj, com_skelTimeStamp) != qfalse) {
        return DObjSkelIsBoneUpToDate(obj, boneIndex);
    }

    size = DObjGetAllocSkelSize(obj);
    storage = Hunk_AllocateTempMemoryInternal(size);
    DObjCreateSkel(obj, storage);
    return qfalse;
}

/* Source: CoDUOMP.exe 0x0045cfe0..0x0045d06c.
 * Name: exact same-module Mac symbol SV_DObjCreateSkelForBones. */
qboolean SV_DObjCreateSkelForBones(int32_t entityNum,
                                   const uint32_t *partBits)
{
    DObj *obj = Com_GetServerDObj(entityNum);
    int32_t size;
    dobj_eval_storage_t *storage;

    if (DObjSkelExists(obj, com_skelTimeStamp) != qfalse) {
        return DObjSkelAreBonesUpToDate(obj, partBits);
    }

    size = DObjGetAllocSkelSize(obj);
    storage = Hunk_AllocateTempMemoryInternal(size);
    DObjCreateSkel(obj, storage);
    return qfalse;
}

/* Source: CoDUOMP.exe 0x0045d070..0x0045d09c.
 * Name: exact same-module Mac symbol SV_DObjUpdateServerTime. */
qboolean SV_DObjUpdateServerTime(int32_t entityNum, float serverTime,
                                 qboolean notify)
{
    DObj *obj = Com_GetServerDObj(entityNum);
    if (obj == NULL)
        return qfalse;
    return DObjUpdateServerInfo(obj, serverTime, notify);
}

/* Source: CoDUOMP.exe 0x0045d0a0..0x0045d0dc.
 * Name: exact same-module Mac symbol SV_DObjInitServerTime. */
void SV_DObjInitServerTime(int32_t entityNum, float serverTime)
{
    DObj *obj = Com_GetServerDObj(entityNum);
    if (obj != NULL) {
        DObjInitServerTime(obj, serverTime);
    }
}

/* Source: CoDUOMP.exe 0x0045d0e0..0x0045d117.
 * Name: exact same-module Mac symbol SV_DObjGetHierarchyBits. */
void SV_DObjGetHierarchyBits(int32_t entityNum, int32_t boneIndex,
                             uint32_t *partBits)
{
    DObjGetHierarchyBits(Com_GetServerDObj(entityNum), boneIndex, partBits);
}

/* Source: CoDUOMP.exe 0x0045d120..0x0045d143.
 * Name: exact same-module Mac symbol SV_DObjCalcAnim. */
void SV_DObjCalcAnim(int32_t entityNum, const uint32_t *partBits)
{
    DObjCalcAnim(Com_GetServerDObj(entityNum), partBits);
}

/* Source: CoDUOMP.exe 0x0045d150..0x0045d181.
 * Name: exact same-module Mac symbol SV_DObjCalcSkel. */
void SV_DObjCalcSkel(int32_t entityNum, const uint32_t *partBits)
{
    DObjCalcSkel(Com_GetServerDObj(entityNum), partBits);
}

/* Source: CoDUOMP.exe 0x0045d190..0x0045d1b3.
 * Name: exact same-module Mac symbol SV_DObjNumBones. */
int32_t SV_DObjNumBones(int32_t entityNum)
{
    return DObjNumBones(Com_GetServerDObj(entityNum));
}

/* Source: CoDUOMP.exe 0x0045d1c0..0x0045d202.
 * Name: exact same-module Mac symbol SV_DObjGetBoneIndex. */
int32_t SV_DObjGetBoneIndex(int32_t entityNum, const char *tagName)
{
    DObj *obj = Com_GetServerDObj(entityNum);
    if (obj == NULL)
        return DOBJ_PART_INDEX_NOT_FOUND;
    return DObjGetBoneIndex(obj, tagName);
}

/* Source: CoDUOMP.exe 0x0045d210..0x0045d247.
 * Name: exact same-module Mac symbol SV_DObjGetMatrixArray. */
DObjSkelMat *SV_DObjGetMatrixArray(int32_t entityNum)
{
    return DObjGetMatrixArray(Com_GetServerDObj(entityNum), 0);
}

/* Source: CoDUOMP.exe 0x0045d250..0x0045d295.
 * Name: exact same-module Mac symbol SV_DObjDisplayAnim. */
void SV_DObjDisplayAnim(int32_t entityNum)
{
    DObj *obj = Com_GetServerDObj(entityNum);
    if (obj != NULL) {
        DObjDisplayAnim(obj);
    }
}

/* Source: CoDUOMP.exe 0x0045d2a0..0x0045d2d7.
 * Name: exact same-module Mac symbol SV_DObjGetRotTransArray. */
DObjAnimMat *SV_DObjGetRotTransArray(int32_t entityNum)
{
    return DObjGetRotTransArray(Com_GetServerDObj(entityNum));
}

/* Source: CoDUOMP.exe 0x0045d2e0..0x0045d332.
 * Name: exact same-module Mac symbol SV_DObjSetRotTransIndex. */
qboolean SV_DObjSetRotTransIndex(int32_t entityNum,
                                 const uint8_t *partBits,
                                 int32_t boneIndex)
{
    return DObjSetRotTransIndex(Com_GetServerDObj(entityNum), partBits, boneIndex);
}

/* Source: CoDUOMP.exe 0x0045d340..0x0045d396.
 * Name: exact same-module Mac symbol SV_DObjSetControlRotTransIndex. */
qboolean SV_DObjSetControlRotTransIndex(int32_t entityNum,
                                        const uint8_t *partBits,
                                        int32_t boneIndex)
{
    return DObjSetControlRotTransIndex(Com_GetServerDObj(entityNum), partBits, boneIndex);
}

/* Source: CoDUOMP.exe 0x0045d3a0..0x0045d3e6.
 * Name: exact same-module Mac symbol SV_DObjGetBounds. */
void SV_DObjGetBounds(int32_t entityNum, vec3_t mins, vec3_t maxs)
{
    DObjGetBounds(Com_GetServerDObj(entityNum), mins, maxs);
}

/* Source: CoDUOMP.exe 0x0045d3f0..0x0045d40f.
 * Name: exact same-module Mac symbol SV_DObjGetTree. */
XAnimTree *SV_DObjGetTree(int32_t entityNum)
{
    return DObjGetTree(Com_GetServerDObj(entityNum));
}
