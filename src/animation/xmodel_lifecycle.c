#include "xmodel.h"

#include "animation_private.h"

/*
 * Complete XModel asset-release callback cluster.
 *
 * Windows authority: CoDUOMP.exe 0x0049cf70..0x0049d084.
 * Linux authority: coduo_lnxded 0x080c19f4..0x080c1b0e.
 * Both engines retain the same no-op surface callback, release the same part
 * name handles in ascending order, and release three LOD surface-name tables
 * in the same order before clearing each table pointer.
 */

void XModelSurfsFree(fileData_t *fileData)
{
    (void)fileData;
}

void XModelPartsFree(fileData_t *fileData)
{
    XModelPartNameTable *table =
        fileData->data.xmodelParts->partNameTableSlot->partNameTable;
    const uint16_t *names = table->handles;
    int32_t count = table->count;
    int32_t partIndex;

    for (partIndex = 0; partIndex < count; ++partIndex) {
        SL_RemoveRefToString(names[partIndex]);
    }
}

void XModelFree(fileData_t *fileData)
{
    XModelInfo *modelInfo = fileData->data.xmodelInfo;
    int32_t lodIndex;

    for (lodIndex = 0; lodIndex < XMODEL_LOD_COUNT; ++lodIndex) {
        int32_t surfaceIndex;

        if (!modelInfo->lodRecords[lodIndex].surfaceNameTable) {
            continue;
        }

        for (surfaceIndex = 0; surfaceIndex < modelInfo->lodRecords[lodIndex].surfaceCount; ++surfaceIndex) {
            SL_RemoveRefToString(modelInfo->lodRecords[lodIndex].surfaceNameTable[surfaceIndex]);
        }
        modelInfo->lodRecords[lodIndex].surfaceNameTable = NULL;
    }
}
