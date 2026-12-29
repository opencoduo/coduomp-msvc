#include "animation_private.h"

#define DOBJ_DEFAULT_SURFACE_NAME "DEFAULT"

/* Sources: CoDUOMP.exe 0x00494e20 and coduo_lnxded 0x080c6d12.
 * Name: same-version Mac symbol DObjGetNumSurfaces. */
int32_t DObjGetNumSurfaces(const DObj *obj,
                           const int32_t *lodIndices)
{
    int32_t surfaceCount = 0;
    int32_t modelIndex;

    for (modelIndex = obj->modelCount - 1; modelIndex >= 0;
         --modelIndex) {
        int32_t lodIndex = lodIndices[modelIndex];
        const XModelSurfs *surfs;

        if (lodIndex < 0) {
            continue;
        }

        surfs =
            obj->models[modelIndex]
                ->info->lodRecords[lodIndex].surfs;
        if (surfs != NULL) {
            surfaceCount += surfs->surfs->surfaceCount;
        }
    }
    return surfaceCount;
}

/* Sources: CoDUOMP.exe 0x00494e60 and coduo_lnxded 0x080c6d9c.
 * Name: same-version Mac symbol DObjGetSurface. */
XSurface *DObjGetSurface(const DObj *obj, int32_t modelIndex,
                         int32_t surfaceIndex,
                         const int32_t *lodIndices)
{
    const XModelSurfs *surfsEntry =
        obj->models[modelIndex]
            ->info->lodRecords[lodIndices[modelIndex]].surfs;

    return surfsEntry->surfs->surfaces[surfaceIndex];
}

/* Sources: CoDUOMP.exe 0x00494e90 and coduo_lnxded 0x080c6de2.
 * The full-width model index matches both original address calculations;
 * the former client declaration's uint8_t parameter was too narrow.
 * Name: same-version Mac symbol DObjGetSurfaceName. */
const char *DObjGetSurfaceName(const DObj *obj, int32_t modelIndex,
                               int32_t surfaceIndex,
                               const int32_t *lodIndices)
{
    uint16_t name = obj->models[modelIndex]->info->lodRecords[lodIndices[modelIndex]].surfaceNameTable[surfaceIndex];

    return name ? SL_ConvertToString(name) : DOBJ_DEFAULT_SURFACE_NAME;
}

/* Sources: CoDUOMP.exe 0x00494ed0 and coduo_lnxded 0x080c6e48.
 * Name: same-version Mac symbol DObjGetSurfaces. */
void DObjGetSurfaces(const DObj *obj,
                     dobj_surface_ref_t *surfaceRefs,
                     uint32_t *partBits,
                     const int32_t *lodIndices)
{
    int32_t modelCount;
    int32_t modelIndex;
    const XModelInfo *info;
    const XModelSurfs *surfsEntry;
    const XModelSurfsData *surfs;
    XSurface **surfaces;
    int32_t surfaceCount;
    int32_t surfaceIndex;
    int32_t lastModelWord;
    int32_t modelPartBase;
    int32_t baseWord;
    int32_t baseBit;
    int32_t rightShift;
    int32_t partWord;
    int32_t wordIndex;

    Com_Memset(partBits, 0, DOBJ_PART_BITSET_WORD_COUNT * sizeof(*partBits));

    /* coduo_lnxded 0x080c6e48 keeps the model count, model info, surface
     * array cursor and destination word index as separate locals. */
    modelCount = obj->modelCount;
    for (modelIndex = 0; modelIndex < modelCount; modelIndex++) {
        if (lodIndices[modelIndex] < 0)
            continue;

        info = obj->models[modelIndex]->info;
        surfsEntry = info->lodRecords[lodIndices[modelIndex]].surfs;
        if (surfsEntry == NULL)
            continue;

        lastModelWord = (info->parts->data.xmodelParts->partNameTableSlot->partNameTable->count - 1) >> 5;
        surfs = surfsEntry->surfs;
        surfaceCount = surfs->surfaceCount;
        modelPartBase = obj->modelPartBaseIndices[modelIndex];
        surfaces = surfs->surfaces;
        baseWord = modelPartBase >> 5;
        baseBit = modelPartBase & 31;

        if (baseBit) {
            rightShift = DOBJ_PART_BITSET_WORD_BITS - baseBit;
            for (surfaceIndex = 0; surfaceIndex < surfaceCount; surfaceIndex++, surfaceRefs++, surfaces++) {
                surfaceRefs->surfaceIndex = (int16_t)surfaceIndex;
                surfaceRefs->modelIndex = (int16_t)modelIndex;
                partBits[baseWord] |= (*surfaces)->boneUsage[0] << baseBit;
                for (partWord = baseWord + 1, wordIndex = 0; wordIndex < lastModelWord; partWord++, wordIndex++)
                    partBits[partWord] |= ((*surfaces)->boneUsage[wordIndex] >> rightShift) | ((*surfaces)->boneUsage[wordIndex + 1] << baseBit);
                /* CoDUOMP.exe 0x0049500a..0x00495022: the carry word uses the
                 * loop's final indices (wordIndex 0 when lastModelWord is
                 * negative) and is written without a mask-capacity test. */
                partBits[partWord] |= (*surfaces)->boneUsage[wordIndex] >> rightShift;
            }
        } else {
            for (surfaceIndex = 0; surfaceIndex < surfaceCount; surfaceIndex++, surfaceRefs++, surfaces++) {
                surfaceRefs->surfaceIndex = (int16_t)surfaceIndex;
                surfaceRefs->modelIndex = (int16_t)modelIndex;
                for (partWord = baseWord, wordIndex = 0; wordIndex <= lastModelWord; partWord++, wordIndex++)
                    partBits[partWord] |= (*surfaces)->boneUsage[wordIndex];
            }
        }
    }
}
