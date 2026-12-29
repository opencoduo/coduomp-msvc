#include "ui_runtime.h"
#include "ui_memory.h"
#include "ui_parse.h"


#include <stddef.h>
#include <stdint.h>
#include <string.h>

void Com_Printf(const char *format, ...);

listBoxDef_t *Item_GetListBoxDef(itemDef_t *item)
{
    if (item->typeValidated == ITEM_TYPE_LISTBOX) {
        return (listBoxDef_t *)item->typeData;
    }
    Com_Printf("^1Menu Error: Expecting type: ITEM_TYPE_LISTBOX\n");
    return NULL;
}

/* No caller keeps a call to 0x30052ac0: Item_GetEditFieldDef and the other
 * edit-field users inline this compare chain, tested in the error message's
 * order. */
qboolean Item_IsEditFieldDef(itemDef_t *item)
{
    if (item->typeValidated == ITEM_TYPE_EDITFIELD || item->typeValidated == ITEM_TYPE_NUMERICFIELD
        || item->typeValidated == ITEM_TYPE_UPREDITFIELD || item->typeValidated == ITEM_TYPE_YESNO
        || item->typeValidated == ITEM_TYPE_BIND || item->typeValidated == ITEM_TYPE_SLIDER
        || item->typeValidated == ITEM_TYPE_TEXT) {
        return qtrue;
    }
    return qfalse;
}

/* The inlined Item_IsEditFieldDef test lets the accepted path fall through
 * to the typeData return and places the error print last (0x30052b2f). */
editFieldDef_t *Item_GetEditFieldDef(itemDef_t *item)
{
    if (Item_IsEditFieldDef(item)) {
        return (editFieldDef_t *)item->typeData;
    }
    Com_Printf("^1Menu Error: Expecting type: ITEM_TYPE_EDITFIELD, "
               "ITEM_TYPE_NUMERICFIELD, ITEM_TYPE_UPREDITFIELD, "
               "ITEM_TYPE_YESNO, ITEM_TYPE_BIND, ITEM_TYPE_SLIDER, "
               "or ITEM_TYPE_TEXT\n");
    return NULL;
}

multiDef_t *Item_GetMultiDef(itemDef_t *item)
{
    if (item->typeValidated == ITEM_TYPE_MULTI) {
        return (multiDef_t *)item->typeData;
    }
    Com_Printf("^1Menu Error: Expecting type: ITEM_TYPE_MULTI\n");
    return NULL;
}

modelDef_t *Item_GetModelDef(itemDef_t *item)
{
    if (item->typeValidated == ITEM_TYPE_MODEL ||
        item->typeValidated == ITEM_TYPE_MENUMODEL) {
        return (modelDef_t *)item->typeData;
    }
    Com_Printf("^1Menu Error: Expecting type: ITEM_TYPE_MODEL, or "
               "ITEM_TYPE_MENUMODEL\n");
    return NULL;
}
