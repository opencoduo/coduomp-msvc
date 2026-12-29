/* Item_ValidateTypeData: retail cgame ui_shared (split from ui_runtime.c). */
#include "ui_runtime.h"
#include "ui_memory.h"
#include "ui_parse.h"


#include <stddef.h>
#include <stdint.h>
#include <string.h>

void Item_ValidateTypeData(itemDef_t *item, int32_t sourceHandle)
{
    editFieldDef_t *editPtr;

    if (item->typeData) {
        if (item->typeValidated != item->type) {
            PC_SourceError(sourceHandle,
                           "Attempting to change type from %d to %d.\n"
                           "Move the type definition higher up in the itemDef.\n",
                           item->typeValidated, item->type);
        }
        return;
    }

    item->typeValidated = item->type;
    if (item->type == ITEM_TYPE_LISTBOX) {
        item->typeData = UI_Alloc(sizeof(listBoxDef_t));
        memset(item->typeData, 0, sizeof(listBoxDef_t));
        /* The edit-field types are tested inline in the error message order;
         * their block follows the multi/model arms (0x30058ddc). */
    } else if (item->type == ITEM_TYPE_EDITFIELD || item->type == ITEM_TYPE_NUMERICFIELD || item->type == ITEM_TYPE_UPREDITFIELD
               || item->type == ITEM_TYPE_YESNO || item->type == ITEM_TYPE_BIND || item->type == ITEM_TYPE_SLIDER
               || item->type == ITEM_TYPE_TEXT) {
        item->typeData = UI_Alloc(sizeof(editFieldDef_t));
        memset(item->typeData, 0, sizeof(editFieldDef_t));
        if (item->type == ITEM_TYPE_EDITFIELD || item->type == ITEM_TYPE_NUMERICFIELD || item->type == ITEM_TYPE_UPREDITFIELD) {
            editPtr = Item_GetEditFieldDef(item);
            if (!editPtr->maxPaintChars) {
                editPtr->maxPaintChars = 256;
            }
        }
    } else if (item->type == ITEM_TYPE_MULTI) {
        /* 0x30058dae: multi and model data are not cleared here. */
        item->typeData = UI_Alloc(sizeof(multiDef_t));
    } else if (item->type == ITEM_TYPE_MODEL || item->type == ITEM_TYPE_MENUMODEL) {
        item->typeData = UI_Alloc(sizeof(modelDef_t));
    }
}
