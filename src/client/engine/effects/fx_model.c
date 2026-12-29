#ifndef FX_MODEL_C_DECLS
#define FX_MODEL_C_DECLS
#include "fx_model.h"

#include "fx_memory.h"
#include "qcommon/hunk.h"
#include "../platform/crt_boundary.h"
#include "../renderer/renderer_api.h"

#include <string.h>

enum {
    FX_MODEL_HUNK_ALIGNMENT = 32,
    FX_MODEL_DOBJ_MODEL_COUNT = 1,
    FX_MODEL_DOBJ_GAME_ID = 0,
    FX_MODEL_RENDERER_LOAD_MODE = 9,
    /* memset fill byte for an all-parts DObj bitset. */
    FX_MODEL_PART_BITS_FILL = 0xff,
    /* strlen("xmodel/"): CFxModel::Register spells the prefix as a pooled literal (0x005a20dc). */
    FX_MODEL_NAME_PREFIX_LENGTH = 7
};
#endif /* FX_MODEL_C_DECLS */

/* FxPrimitives (fx_primitives.cpp) includes piece 2 where retail emits it; the
 * registration pool allocators are fx_model.h inlines. */
#if !defined(FX_MODEL_C_PIECE) || FX_MODEL_C_PIECE == 2
/* List head: FxPrimitives explicit zero, region 2 0x0389fe80 after fxBoltFrames. */
fx_model_registration_t *fxModelRegistrations = 0;

/* Source: CoDUOMP.exe 0x004a0c50..0x004a0c5d.  Name: same-module Mac symbol
 * FxModelAlloc(int) (Mac 0x19530, Hunk_AllocInternal), the XModel-load
 * allocator used by CFxModel::Register. */
void *FxModelAlloc(size_t size)
{
    return Hunk_AllocInternal(size);
}

/* Source: CoDUOMP.exe 0x004a0c60..0x004a0dc7.
 * Name: same-module Mac symbol CFxModel::Register. */
DObj *CFxModel::Register(const char *name)
{
    fx_model_registration_t *registration;
    XModel *model;
    DObjModel descriptor;
    DObj *obj;
    dobj_eval_storage_t *storage;
    uint32_t partBits[DOBJ_PART_BITSET_WORD_COUNT];

    if (coduo_crt_strnicmp(name, "xmodel/", FX_MODEL_NAME_PREFIX_LENGTH) != 0) {
        return NULL;
    }

    for (registration = fxModelRegistrations;
         registration != NULL;
         registration = registration->next) {
        if (coduo_crt_stricmp(name, registration->name) == 0) {
            return &registration->dobj;
        }
    }

    /* The pool allocator is callee-cleanup (RET 4 at 0x004a5212). */
    registration =
        (fx_model_registration_t *)FxModelRegistration_New(sizeof(*registration));
    if (registration == NULL) {
        return NULL;
    }

    model = XModelPrecache(
        name + FX_MODEL_NAME_PREFIX_LENGTH, XMODEL_LOAD_SURFACES_PREPROCESSED,
        FxModelAlloc, FxModelAlloc);
    if (model == NULL) {
        FxModelRegistration_Delete(registration);
        return NULL;
    }

    /* Retail stores the descriptor model and tag before the renderer call
     * (0x004a0cfe) and leaves the halfword at +0x0a unwritten.
     * 0x004a0cfb..0x004a0d17 calls renderer export slot 3:
     * RegisterModel(name, 9), tests AX, and stores that renderer handle into
     * the DObj descriptor. This is not an SL_GetString call. */
    descriptor.model = model;
    descriptor.tagName = NULL;
    descriptor.modelIndex = (int16_t)
        re.RegisterModel(name, FX_MODEL_RENDERER_LOAD_MODE);
    if (descriptor.modelIndex == 0) {
        FxModelRegistration_Delete(registration);
        return NULL;
    }

    descriptor.ignoreCollision = 0;
    /* Retail addresses the inlined skeleton helpers through &dobj (ESI). */
    obj = &registration->dobj;
    DObjCreate(&descriptor, FX_MODEL_DOBJ_MODEL_COUNT, NULL,
               obj, FX_MODEL_DOBJ_GAME_ID);

    /* Mac CFxModel::Register 0x191d0 calls FxModelAlloc
     * for the skeleton and memsets the part bits after DObjCreateSkel; with
     * both calls LTCG interleaves the fill with the inlined skeleton clear as
     * retail does (0x004a0d49..0x004a0d7b). */
    storage = (dobj_eval_storage_t *)FxModelAlloc((size_t)DObjGetAllocSkelSize(obj));
    DObjCreateSkel(obj, storage);
    memset(partBits, FX_MODEL_PART_BITS_FILL, sizeof(partBits));
    DObjCalcAnim(obj, partBits);
    DObjCalcSkel(obj, partBits);

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    strcpy(registration->name, name);
    registration->next = fxModelRegistrations;
    fxModelRegistrations = registration;
    return obj;
}

/* Source: CoDUOMP.exe 0x004a0dd0.  Name and int parameter: same-module Mac
 * symbol CFxModel::DObjForHandle(int).  Windows stores the DObj address in
 * the media handle, so the body is a bare return; retail has no caller
 * because CreateEffect's emitter arm inlines it (Mac 0x1b948). */
DObj *CFxModel::DObjForHandle(int handle)
{
    return (DObj *)handle;
}

/* Source: CoDUOMP.exe 0x004a0de0..0x004a0ded.
 * Name: same-module Mac symbol CFxModel::NameForDObj. */
const char *CFxModel::NameForDObj(DObj *obj)
{
    const fx_model_registration_t *registration;

    if (obj == NULL) {
        return "";
    }
    registration =
        (const fx_model_registration_t *)(
            (const uint8_t *)obj -
            offsetof(fx_model_registration_t, dobj));
    return registration->name;
}

/* Source: CoDUOMP.exe 0x004a0df0..0x004a0e33.
 * Name: same-module Mac symbol CFxModel::Clean. */
void CFxModel::Clean()
{
    while (fxModelRegistrations != NULL) {
        fx_model_registration_t *registration = fxModelRegistrations;
        fxModelRegistrations = registration->next;
        DObjFree(&registration->dobj, qtrue);
        FxModelRegistration_Delete(registration);
    }
}
#endif
