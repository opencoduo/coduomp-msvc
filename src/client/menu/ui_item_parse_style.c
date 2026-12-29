/* ItemParse_style: retail cgame ui_shared (split from ui_parse_direct_handlers.c). */
#include "ui_parse.h"
#include "ui_runtime.h"

#include <string.h>

#define PARSE_ITEM_STRING(fn, field) \
    qboolean fn(itemDef_t *item, int handle) { return PC_String_Parse(handle, &item->field) != 0; }
#define PARSE_ITEM_SCRIPT(fn, field) \
    qboolean fn(itemDef_t *item, int handle) { return PC_Script_Parse(handle, &item->field) != 0; }
#define PARSE_ITEM_INT(fn, field) \
    qboolean fn(itemDef_t *item, int handle) { return PC_Int_Parse(handle, &item->field) != 0; }
#define PARSE_ITEM_FLOAT(fn, field) \
    qboolean fn(itemDef_t *item, int handle) { return PC_Float_Parse(handle, &item->field) != 0; }
#define PARSE_MENU_STRING(fn, field) \
    qboolean fn(menuDef_t *menu, int handle) { return PC_String_Parse(handle, &menu->field) != 0; }
#define PARSE_MENU_SCRIPT(fn, field) \
    qboolean fn(menuDef_t *menu, int handle) { return PC_Script_Parse(handle, &menu->field) != 0; }
#define PARSE_MENU_INT(fn, field) \
    qboolean fn(menuDef_t *menu, int handle) { return PC_Int_Parse(handle, &menu->field) != 0; }
#define PARSE_MENU_FLOAT(fn, field) \
    qboolean fn(menuDef_t *menu, int handle) { return PC_Float_Parse(handle, &menu->field) != 0; }

void Com_Printf(const char *format, ...);

// Source RVA: 0x30059410
PARSE_ITEM_INT(ItemParse_style, window.style)

// Source RVA: 0x30059430
qboolean ItemParse_decoration(itemDef_t *item, int handle) { (void)handle; item->window.flags |= WINDOW_DECORATION; return qtrue; }

// Source RVA: 0x30059440
qboolean ItemParse_notselectable(itemDef_t *item, int handle)
{
    listBoxDef_t *listPtr;

    Item_ValidateTypeData(item, handle);
    listPtr = Item_GetListBoxDef(item);
    if (!listPtr) {
        return qfalse;
    }
    if (item->type == ITEM_TYPE_LISTBOX) {
        listPtr->notselectable = qtrue;
    }
    return qtrue;
}
// Source RVA: 0x300594a0
qboolean ItemParse_wrapped(itemDef_t *item, int handle) { (void)handle; item->window.flags |= WINDOW_WRAPPED; return qtrue; }
// Source RVA: 0x300594c0
qboolean ItemParse_autowrapped(itemDef_t *item, int handle) { (void)handle; item->window.flags |= WINDOW_AUTOWRAPPED; return qtrue; }
// Source RVA: 0x300594e0
qboolean ItemParse_horizontalscroll(itemDef_t *item, int handle) { (void)handle; item->window.flags |= WINDOW_HORIZONTAL; return qtrue; }

// Source RVA: 0x30059500
qboolean ItemParse_type(itemDef_t *item, int handle)
{
    if (!PC_Int_Parse(handle, &item->type)) return qfalse;
    Item_ValidateTypeData(item, handle);
    return qtrue;
}

// Source RVA: 0x30059540
qboolean ItemParse_elementwidth(itemDef_t *item, int handle)
{
    listBoxDef_t *listPtr;

    Item_ValidateTypeData(item, handle);
    listPtr = Item_GetListBoxDef(item);
    if (!listPtr) {
        return qfalse;
    }
    return PC_Float_Parse(handle, &listPtr->elementWidth) != 0;
}

// Source RVA: 0x300595a0
qboolean ItemParse_elementheight(itemDef_t *item, int handle)
{
    listBoxDef_t *listPtr;

    Item_ValidateTypeData(item, handle);
    listPtr = Item_GetListBoxDef(item);
    if (!listPtr) {
        return qfalse;
    }
    return PC_Float_Parse(handle, &listPtr->elementHeight) != 0;
}
// Source RVA: 0x30059600
PARSE_ITEM_FLOAT(ItemParse_feeder, special)

// Source RVA: 0x30059620
// Unlike its elementwidth/elementheight siblings, ItemParse_elementtype checks
// typeData FIRST and returns qfalse SILENTLY when it is NULL (0x3005963b test / 0x3005963d
// je 0x30059655), only THEN testing typeValidated and printing the ITEM_TYPE_LISTBOX
// error (0x3005963f cmp / 0x30059648 push).
qboolean ItemParse_elementtype(itemDef_t *item, int handle)
{
    listBoxDef_t *list;
    Item_ValidateTypeData(item, handle);
    if (item->typeData == NULL) return qfalse;
    list = Item_GetListBoxDef(item);
    if (list == NULL) return qfalse;
    return PC_Int_Parse(handle, &list->elementStyle) != 0;
}

#undef PARSE_ITEM_STRING
#undef PARSE_ITEM_SCRIPT
#undef PARSE_ITEM_INT
#undef PARSE_ITEM_FLOAT
#undef PARSE_MENU_STRING
#undef PARSE_MENU_SCRIPT
#undef PARSE_MENU_INT
#undef PARSE_MENU_FLOAT
