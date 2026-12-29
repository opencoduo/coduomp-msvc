// Source: uo_cgame_mp_x86.dll 0x30059f80..0x3005a0e2;
//         uo_ui_mp_x86.dll    0x4001baf0..0x4001bc52.
// The transformation is identical; parser token reads use the owning module's
// canonical trap_PC_ReadToken boundary.

#include "ui_parse.h"
#include "ui_memory.h"
#include "ui_runtime.h"

qboolean ItemParse_cvarFloatList(itemDef_t *item, int handle)
{
    pc_token_t token;
    multiDef_t *multiPtr;
    Item_ValidateTypeData(item, handle);
    if (!item->typeData)
        return qfalse;
    multiPtr = Item_GetMultiDef(item);
    if (!multiPtr)
        return qfalse;

    multiPtr->count = 0;
    multiPtr->strDef = qfalse;

    if (!trap_PC_ReadToken(handle, &token))
        return qfalse;
    if (*token.string != '{') {
        return qfalse;
    }
    while (1) {
        if (!trap_PC_ReadToken(handle, &token)) {
            PC_SourceError(handle, "end of file inside menu item\n");
            return qfalse;
        }

        if (*token.string == '}') {
            return qtrue;
        }

        if (*token.string == ',' || *token.string == ';') {
            continue;
        }

        multiPtr->cvarList[multiPtr->count] = String_Alloc(token.string);
        if (!PC_Float_Parse(handle, &multiPtr->cvarValue[multiPtr->count]))
            return qfalse;

        multiPtr->count++;
        if (multiPtr->count >= MAX_MULTI_CVARS) {
            return qfalse;
        }
    }
}
