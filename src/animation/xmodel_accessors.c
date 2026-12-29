#ifndef XMODEL_ACCESSORS_C_DECLS
#define XMODEL_ACCESSORS_C_DECLS
#include "xmodel.h"

#include "animation_private.h"

#include <string.h>

#ifndef XMODEL_TRIANGLE_INDEX_COUNT
#define XMODEL_TRIANGLE_INDEX_COUNT XSURFACE_TRIANGLE_INDEX_COUNT
#endif
enum {
    XMODEL_BONE_INDEX_NOT_FOUND = -1,
    XMODEL_LOD_NOT_FOUND = -1
};
#endif /* XMODEL_ACCESSORS_C_DECLS */

#if !defined(XMODEL_ACCESSORS_C_PIECE) || XMODEL_ACCESSORS_C_PIECE == 1

/* This state is owned exclusively by the three public LOD-test accessors.
 * CoDUOMP.exe uses RVA 0x78d500 for the distance override, RVA 0x78d504 for
 * the enable byte and RVA 0x78d508 for 20-byte LOD records. coduo_lnxded uses
 * RVA 0x40e9c0, RVA 0x40e9bc and RVA 0x40e980, respectively. Retail stores
 * and reads the enable flag as one byte (0x49ed1e, 0x49ed2c, 0x49ed90).
 * Names chosen for region-1 key order after xmodel_defaultGlob (no source names known). */
float xmodel_testLodDist;
unsigned char xmodel_testLodsEnable;
XModelLodInfo xmodel_testLodTable[XMODEL_LOD_COUNT];

/*
 * Complete common XModel/XSurface accessor cluster.
 *
 * Windows authority: CoDUOMP.exe 0x0049e690..0x0049ee01, with
 * XSurfaceGetTris at 0x0049e7e0 and XModelGetName at 0x0049e8c0.
 * Linux authority: coduo_lnxded 0x080c3f5e..0x080c4657.
 * The different optimizer output retains the same field walks, signed count
 * domains, comparisons, and returned values.
 */

int32_t XModelNumBones(const XModel *model)
{
    return model->info->parts->data.xmodelParts
        ->partNameTableSlot->partNameTable->count;
}

const uint16_t *XModelBoneNames(const XModel *model)
{
    return model->info->parts->data.xmodelParts
        ->partNameTableSlot->partNameTable->handles;
}

int32_t XModelGetBoneIndex(const XModel *model, uint16_t partName)
{
    const XModelPartNameTable *table =
        model->info->parts->data.xmodelParts
            ->partNameTableSlot->partNameTable;
    const uint16_t *names = table->handles;
    int32_t index;

    /* 0x0049e6b0: the scan leaves -1 in the index when no name matches; the
     * names local keeps retail's indexed [table+index*2+2] compare. */
    for (index = table->count - 1; index >= 0; --index) {
        if (partName == names[index]) {
            break;
        }
    }
    return index;
}

void XModelGetBounds(const XModel *model, vec3_t mins, vec3_t maxs)
{
    const XModelInfo *info = model->info;

    mins[0] = info->mins[0];
    mins[1] = info->mins[1];
    mins[2] = info->mins[2];
    maxs[0] = info->maxs[0];
    maxs[1] = info->maxs[1];
    maxs[2] = info->maxs[2];
}

int32_t XModelGetSurfaces(const XModel *model, XSurface ***surfacesOut,
                          int32_t lodIndex)
{
    /* Two full chains, not a surfs local: retail's inlined copies keep the
     * info pointer in EDX (R_RefreshXModels_ARB 0x518264). */
    *surfacesOut = model->info->lodRecords[lodIndex].surfs->surfs->surfaces;
    return model->info->lodRecords[lodIndex].surfs->surfs->surfaceCount;
}

const char *XModelGetSurfaceName(const XModel *model,
                                 int32_t surfaceIndex, int32_t lodIndex)
{
    uint16_t name = model->info->lodRecords[lodIndex].surfaceNameTable[surfaceIndex];

    return name ? SL_ConvertToString(name) : XMODEL_DEFAULT_NAME;
}

XSurface *XSurfaceCloneSurface(const XSurface *surface,
                               xmodel_asset_alloc_fn alloc)
{
    XSurface *clone = (XSurface *)alloc(sizeof(*clone));

    *clone = *surface;
    clone->optimizedDataATI = NULL;
    clone->optimizedDataNV = NULL;
    clone->texCoords = (XSurfaceTexCoord *)alloc(clone->vertexCount * sizeof(clone->texCoords[0]));
    Com_Memcpy(clone->texCoords, surface->texCoords, clone->vertexCount * sizeof(clone->texCoords[0]));
    return clone;
}

int32_t XSurfaceGetNumVerts(const XSurface *surface)
{
    return surface->vertexCount;
}

int32_t XSurfaceGetNumTris(const XSurface *surface)
{
    return surface->triangleCount;
}

int32_t XSurfaceTileMode(const XSurface *surface)
{
    return surface->tileMode;
}

/* Retail 0x0049e7e0 (CX = base index, EDX = surface, EAX = destination):
 * a nonzero base adds the packed base to two triangles (three dwords) per
 * pass for triangleCount >> 1 passes with no zero-count test and no odd
 * triangle tail; a zero base copies triangleCount * 6 bytes. */
void XSurfaceGetTris(const XSurface *surface,
                     XSurfaceTriangle *triangles, int16_t baseIndex)
{
    unsigned int packedBase;
    const unsigned int *from;
    unsigned int *to;
    int pairs;
    int i;

    if (baseIndex) {
        packedBase = (unsigned short)baseIndex | ((unsigned short)baseIndex << 16);
        from = (const unsigned int *)surface->triangles;
        to = (unsigned int *)triangles;
        pairs = surface->triangleCount >> 1;
        do {
            for (i = 0; i < XMODEL_TRIANGLE_INDEX_COUNT; i++) {
                *to++ = *from++ + packedBase;
            }
        } while (--pairs);
    } else {
        memcpy(triangles, surface->triangles, surface->triangleCount * sizeof(surface->triangles[0]));
    }
}

uint8_t *XSurfaceGetVertexInfoArray(const XSurface *surface)
{
    /* Windows returns this pointer in EAX.  Linux returns a one-pointer
     * aggregate through a hidden result slot (0x080c426a); the observable
     * payload is the same field and the retained Linux engine has no caller
     * that depends on the compiler-specific aggregate ABI. */
    return surface->vertexData.blendPrimaryStream;
}

vec2_t *XSurfaceGetTexCoordArray(const XSurface *surface)
{
    return surface->texCoords;
}

XSurfaceWeightedPoint *XSurfaceGetBlendInfoArray(
    const XSurface *surface)
{
    return surface->weightedPoints;
}

int32_t XSurfaceGetBoneIndex(const XSurface *surface)
{
    return surface->boneIndex;
}

void XSurfaceRemapTextureCoordinates(XSurface *surface,
                                     const vec2_t scale,
                                     const vec2_t offset,
                                     int32_t sourceUIndex,
                                     int32_t sourceVIndex)
{
    vec2_t *texCoord = surface->texCoords;
    int32_t remainingVertices = surface->vertexCount;

    while (remainingVertices) {
        const float sourceV = (*texCoord)[sourceVIndex];
        const float sourceU = (*texCoord)[sourceUIndex];

        (*texCoord)[0] = offset[0] + scale[0] * sourceU;
        (*texCoord)[1] = offset[1] + scale[1] * sourceV;
        ++texCoord;
        --remainingVertices;
    }
}

const char *XModelGetName(const XModel *model)
{
    return model->name;
}

int32_t XModelGetContents(const XModel *model)
{
    return model->info->contents;
}
#endif

#if !defined(XMODEL_ACCESSORS_C_PIECE) || XMODEL_ACCESSORS_C_PIECE == 2
int32_t XModelGetNumLods(const XModel *model)
{
    return model->info->lodCount;
}

int XModelGetModelFileCount(const XModel *model)
{
    return model->info->modelFileCount;
}

void XModelSetTestLods(int32_t lodIndex, float distance)
{
    if (lodIndex == 0) {
        xmodel_testLodsEnable = distance >= 0.0f;
    }
    if (distance < 0.0f) {
        distance = 0.0f;
    }
    xmodel_testLodTable[lodIndex].distance = distance;
}

void XModelSetTestLodDist(float distance)
{
    xmodel_testLodDist = distance > 0.0f ? distance : 0.0f;
}

int32_t XModelGetLodForDist(const XModel *model, float distance)
{
    const XModelLodInfo *lodRecords;
    int32_t lodCount;
    int32_t lodIndex;

    /* CoDUOMP.exe 0x0049ed90..0x0049edcc: model->info is read once for the
     * record base and again for the count after the distance override. */
    if (!xmodel_testLodsEnable)
        lodRecords = model->info->lodRecords;
    else
        lodRecords = xmodel_testLodTable;

    if (xmodel_testLodDist != 0.0f)
        distance = xmodel_testLodDist;

    lodCount = model->info->lodCount;
    for (lodIndex = 0; lodIndex < lodCount; ++lodIndex) {
        if (lodRecords[lodIndex].distance == 0.0f ||
            distance < lodRecords[lodIndex].distance) {
            return lodIndex;
        }
    }
    return XMODEL_LOD_NOT_FOUND;
}
#endif
