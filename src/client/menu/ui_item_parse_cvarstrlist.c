// Source: uo_cgame_mp_x86.dll 0x30059e20..0x30059f7c;
//         uo_ui_mp_x86.dll    0x4001b990..0x4001baec.
// The transformation is identical; parser token reads use the owning module's
// canonical trap_PC_ReadToken boundary.

#include "ui_parse.h"
#include "ui_memory.h"
#include "ui_runtime.h"

qboolean ItemParse_cvarStrList(itemDef_t *item, int handle)
{
    pc_token_t token;
    multiDef_t *multiPtr;
    int pass;

    Item_ValidateTypeData(item, handle);
    if (!item->typeData)
        return qfalse;
    multiPtr = Item_GetMultiDef(item);
    if (!multiPtr)
        return qfalse;

    multiPtr->count = 0;
    multiPtr->strDef = qtrue;

    if (!trap_PC_ReadToken(handle, &token))
        return qfalse;
    if (*token.string != '{') {
        return qfalse;
    }

    pass = 0;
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

        if (pass == 0) {
            multiPtr->cvarList[multiPtr->count] = String_Alloc(token.string);
            pass = 1;
        } else {
            multiPtr->cvarStr[multiPtr->count] = String_Alloc(token.string);
            pass = 0;
            multiPtr->count++;
            if (multiPtr->count >= MAX_MULTI_CVARS) {
                return qfalse;
            }
        }
    }
}
