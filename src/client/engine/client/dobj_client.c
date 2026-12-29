#include "cgame.h"

#include "../animation/dobj.h"

/* Source: CoDUOMP.exe 0x00401c50..0x00401c75.
 * Name: exact same-module Mac symbol CL_DObjInvalidateSkels. The unsigned
 * addition preserves the original wrapping INC before zero is skipped. */
void CL_DObjInvalidateSkels(void)
{
    com_skelTimeStamp =
        (int32_t)((uint32_t)com_skelTimeStamp + 1u);
    if (com_skelTimeStamp == 0)
        com_skelTimeStamp = 1;

    Hunk_ClearTempMemory();
}

/* Source: CoDUOMP.exe 0x00401c80..0x00401c84.
 * Name and arguments: exact same-module Mac symbol CL_DObjCalcAnim. MSVC
 * emits the body as a tail-call wrapper and separately inlines it into the
 * cgame syscall dispatcher. */
void CL_DObjCalcAnim(DObj *obj, const uint32_t *partBits)
{
    DObjCalcAnim(obj, partBits);
}

/* Source: CoDUOMP.exe 0x00401c90..0x00401c98, retained uncalled copy.
 * Name: same-module Mac symbol FloatAsInt (the cgame unit's static copy). */
static int FloatAsInt(float f)
{
    int temp;

    *(float *)&temp = f;
    return temp;
}

/* Source: CoDUOMP.exe 0x00401ca0..0x00401d29.
 * Name: exact same-module Mac symbol CL_DObjCreateSkelForBone. */
qboolean CL_DObjCreateSkelForBone(DObj *obj, int32_t boneIndex)
{
    int32_t size;
    dobj_eval_storage_t *storage;

    if (DObjSkelExists(obj, com_skelTimeStamp) != qfalse)
        return DObjSkelIsBoneUpToDate(obj, boneIndex);

    size = DObjGetAllocSkelSize(obj);
    storage = Hunk_AllocateTempMemoryInternal(size);
    DObjCreateSkel(obj, storage);
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00401d30..0x00401d9e.
 * Name: exact same-module Mac symbol CL_DObjCreateSkelForBones. */
qboolean CL_DObjCreateSkelForBones(
    DObj *obj, const uint32_t *partBits)
{
    dobj_eval_storage_t *storage;

    if (DObjSkelExists(
            obj, com_skelTimeStamp) != qfalse) {
        return DObjSkelAreBonesUpToDate(obj, partBits);
    }

    storage =
        Hunk_AllocateTempMemoryInternal(
            (size_t)DObjGetAllocSkelSize(obj));
    DObjCreateSkel(obj, storage);
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00401da0..0x00401dab.
 * Name and arguments: exact same-module Mac symbol CL_DObjCalcSkel. The
 * Windows register-call wrapper moves obj into EAX and forwards partBits on
 * the stack; the core function has the ordinary portable signature below. */
void CL_DObjCalcSkel(DObj *obj, const uint32_t *partBits)
{
    DObjCalcSkel(obj, partBits);
}
