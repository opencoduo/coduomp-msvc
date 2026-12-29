#ifndef RENDERER_MODEL_BOUNDS_C_DECLS
#define RENDERER_MODEL_BOUNDS_C_DECLS
#include "backend.h"

#include "../animation/dobj.h"
#include "qcommon/hunk.h"

#include <float.h>
#endif /* RENDERER_MODEL_BOUNDS_C_DECLS */

#if !defined(RENDERER_MODEL_BOUNDS_C_PIECE) || RENDERER_MODEL_BOUNDS_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00517430..0x00517626.
 *
 * Name and normal four-argument source signature: same-module Mac symbol
 * R_GetXModelBounds. MSVC LTCG passed transform in EBX at the sole Windows
 * call site and inlined DObjBad, DObjGetMatrixArray, DObjGetSurface, and
 * XSurfaceGetNumVerts. The corresponding Mac function retains those source
 * calls and receives obj/transform/mins/maxs in r3/r4/r5/r6.
 *
 * The scalar expressions retain the Windows x87 multiply/add order. The
 * explicit comparisons also retain its unordered behavior: a NaN vertex
 * component changes neither bound. */
void R_GetXModelBounds(const DObj *obj, const axis_t transform,
                       vec3_t mins, vec3_t maxs)
{
    int32_t lodIndex;
    uint32_t partBits[DOBJ_PART_BITSET_WORD_COUNT];
    vec3_t surfaceVertices[XMODEL_MAX_VERTICES];
    int32_t surfaceCount;
    dobj_surface_ref_t *surfaceRefs;
    int32_t surfaceRefIndex;

    if (DObjBad(obj) != qfalse) {
        mins[0] = -FLT_MAX;
        mins[1] = -FLT_MAX;
        mins[2] = -FLT_MAX;
        maxs[0] = FLT_MAX;
        maxs[1] = FLT_MAX;
        maxs[2] = FLT_MAX;
        return;
    }

    mins[0] = FLT_MAX;
    mins[1] = FLT_MAX;
    mins[2] = FLT_MAX;
    maxs[0] = -FLT_MAX;
    maxs[1] = -FLT_MAX;
    maxs[2] = -FLT_MAX;

    /* 0x00517486: the LOD selector is cleared after both bounds. */
    lodIndex = 0;
    surfaceCount = DObjGetNumSurfaces(obj, &lodIndex);
    surfaceRefs = CODUO_ALLOCA(
        (size_t)surfaceCount * sizeof(surfaceRefs[0]));
    DObjGetSurfaces(obj, surfaceRefs, partBits, &lodIndex);

    for (surfaceRefIndex = 0;
         surfaceRefIndex < surfaceCount; ++surfaceRefIndex) {
        const DObjSkelMat *matrixArray;
        XSurface *surface;
        int32_t vertexCount;
        const vec3_t *vertex;
        float transformed;

        /* Mac shape: the reference is indexed in place for each query. */
        matrixArray = DObjGetMatrixArray(obj, surfaceRefs[surfaceRefIndex].modelIndex);
        surface = DObjGetSurface(obj, surfaceRefs[surfaceRefIndex].modelIndex, surfaceRefs[surfaceRefIndex].surfaceIndex, &lodIndex);

        /* 0x00517532: the vertex count is read once, before the skinning
         * call; 0x005175cc..0x005175d6 counts it down in a frame slot. */
        vertexCount = XSurfaceGetNumVerts(surface);
        XSurfaceGetVerts(surface, matrixArray, surfaceVertices, NULL, NULL);

        /* 0x00517562..0x00517606: each transformed lane stays on the x87
         * stack through both bound tests. */
        vertex = surfaceVertices;
        /* Lane products are ordered by c2's stable rank sort, whose equal-rank
         * keys come from the temporaries' numbers mod 4.
         * Reading y through `vy` makes c2 base the vertex IV at z (retail
         * [ecx-8]/[ecx-4]/[ecx]). Each parenthesised product and each
         * value-neutral `(float)` is one c1 node: a parenthesised product
         * sorts before the plain one, and the node counts set the lane
         * temporaries' numbers, which give every lane retail's order and
         * operand roles (0x00517562..0x00517606). The
         * term order written inside a lane is inert. */
        while (vertexCount-- > 0) {
            const float *vy = &(*vertex)[1];

            transformed = (float)((transform[0][0] * (*vertex)[0]) + ((*vertex)[2] * transform[2][0]) + transform[1][0] * vy[0]);
            if (mins[0] > transformed)
                mins[0] = transformed;
            if (maxs[0] < transformed)
                maxs[0] = transformed;
            transformed = (float)((transform[2][1] * (*vertex)[2]) + (transform[1][1] * vy[0]) + transform[0][1] * (*vertex)[0]);
            if (mins[1] > transformed)
                mins[1] = transformed;
            if (maxs[1] < transformed)
                maxs[1] = transformed;
            transformed = (float)(((*vertex)[2] * transform[2][2]) + (transform[1][2] * vy[0]) + transform[0][2] * (*vertex)[0]);
            if (mins[2] > transformed)
                mins[2] = transformed;
            if (maxs[2] < transformed)
                maxs[2] = transformed;
            ++vertex;
        }
    }
}

/* Source: CoDUOMP.exe 0x00517630..0x00517639 and 0x00517640..0x00517649.
 * Two unreferenced 32-byte-aligned hunk allocators: each takes the size in
 * ECX (LTCG convention; their only users inlined them, as R_LoadXModel's
 * shader-handle allocation at 0x005176ed shows) and tail-jumps to
 * Hunk_AllocAlignInternal with the alignment in EAX. No direct code/data
 * xrefs and no named Mac counterparts, so their source identities remain
 * unresolved. */
void *FUN_00517630(int size)
{
    return Hunk_AllocAlignInternal(size, HUNK_ALIGNMENT);
}

void *FUN_00517640(int size)
{
    return Hunk_AllocAlignInternal(size, HUNK_ALIGNMENT);
}
#endif

#if !defined(RENDERER_MODEL_BOUNDS_C_PIECE) || RENDERER_MODEL_BOUNDS_C_PIECE == 2
/* Source: CoDUOMP.exe 0x005181b0..0x00518217.
 * Name and signature: same-module Mac R_ModelBounds and renderer export slot
 * 41. Windows LTCG inlines R_GetModelByHandle. A non-brush model has no
 * bmodel_t and therefore reports an all-zero box. */
void R_ModelBounds(int32_t modelHandle, vec3_t mins, vec3_t maxs)
{
    model_t *model = R_GetModelByHandle(modelHandle);

    if (model->bmodel != NULL) {
        mins[0] = model->bmodel->bounds[0][0];
        mins[1] = model->bmodel->bounds[0][1];
        mins[2] = model->bmodel->bounds[0][2];
        maxs[0] = model->bmodel->bounds[1][0];
        maxs[1] = model->bmodel->bounds[1][1];
        maxs[2] = model->bmodel->bounds[1][2];
        return;
    }

    mins[0] = mins[1] = mins[2] = 0.0f;
    maxs[0] = maxs[1] = maxs[2] = 0.0f;
}
#endif
