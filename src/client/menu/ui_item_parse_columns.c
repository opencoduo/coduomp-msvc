// Source: uo_cgame_mp_x86.dll 0x30059670..0x3005973f;
//         uo_ui_mp_x86.dll    0x4001b1e0..0x4001b2af (exact after rebasing).
//
// ItemParse_columns — menu itemDef "columns" keyword handler.
//
// Name resolution: the .data keyword-table entry at 0x3008b410 pairs the string
// "columns" (0x3007b348) with this handler, which fixes the name as the Q3
// ui_shared.c ItemParse_columns.
//
// The function first ensures the item's listbox typeData is allocated via
// Item_ValidateTypeData(item, handle), then requires the item to have validated
// as ITEM_TYPE_LISTBOX (itemDef_t.typeValidated, +0xcc). It parses one leading
// int (numColumns, clamped to MAX_LB_COLUMNS = 16) then three ints per column
// (pos, width, maxChars) into listBoxDef_t.columnInfo[]. Any failed integer
// parse returns qfalse.
//
// i386 register ABI (recorded, expressed as ordinary C):
//   - item arrives in the arg0 stack slot (entry+4), loaded into EBX.
//   - handle arrives in the arg1 stack slot (entry+8), loaded into EDI and kept
//     across the whole body as the parse handle for PC_Int_Parse.
//   - Item_ValidateTypeData is called with item in EAX and handle on the stack.
//   - PC_Int_Parse is called with handle in EDI and the out int* in EBX.
// The numColumns local reuses the arg0 stack slot (entry+4) once `item` is no
// longer needed (EBX is repurposed as the PC_Int_Parse out-pointer register).

#include "ui_parse.h"
#include "ui_runtime.h"

qboolean ItemParse_columns(itemDef_t *item, int handle)
{
    int num, i;
    listBoxDef_t *listPtr;

    Item_ValidateTypeData(item, handle);
    if (!item->typeData)
        return qfalse;
    listPtr = Item_GetListBoxDef(item);
    if (!listPtr)
        return qfalse;
    if (PC_Int_Parse(handle, &num)) {
        if (num > MAX_LB_COLUMNS) {
            num = MAX_LB_COLUMNS;
        }
        listPtr->numColumns = num;
        for (i = 0; i < num; i++) {
            int pos, width, maxChars;

            if (PC_Int_Parse(handle, &pos) && PC_Int_Parse(handle, &width) && PC_Int_Parse(handle, &maxChars)) {
                listPtr->columnInfo[i].pos = pos;
                listPtr->columnInfo[i].width = width;
                listPtr->columnInfo[i].maxChars = maxChars;
            } else {
                return qfalse;
            }
        }
    } else {
        return qfalse;
    }
    return qtrue;
}
