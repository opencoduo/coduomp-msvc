/*
 * Shared cgame/UI parser keyword handlers.
 *
 * Direct comparison of the original instruction streams proves that the 92
 * retained handlers are identical between uo_cgame_mp_x86.dll
 * 0x30058ef0..0x3005ab9b and uo_ui_mp_x86.dll
 * 0x4001aa60..0x4001c7eb after rebasing image-local references.  The two
 * original MenuParse_visible bodies are intentionally excluded: cgame sets
 * WINDOW_VISIBLE when the parsed value is nonzero, whereas UI only consumes
 * the integer.  MenuParse_itemDef also remains module-local because the two
 * DLLs use different allocation and Item_Parse calling boundaries.
 */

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

// Source RVA: 0x30059740
PARSE_ITEM_INT(ItemParse_border, window.border)
// Source RVA: 0x30059760
PARSE_ITEM_FLOAT(ItemParse_bordersize, window.borderSize)

// Source RVA: 0x30059780
qboolean ItemParse_visible(itemDef_t *item, int handle)
{
    int visible;
    if (!PC_Int_Parse(handle, &visible)) return qfalse;
    if (visible) item->window.flags |= WINDOW_VISIBLE;
    return qtrue;
}

// Source RVA: 0x300597b0
qboolean ItemParse_ownerdraw(itemDef_t *item, int handle)
{
    if (!PC_Int_Parse(handle, &item->window.ownerDraw)) return qfalse;
    item->type = ITEM_TYPE_OWNERDRAW;
    return qtrue;
}
// Source RVA: 0x300597e0
PARSE_ITEM_INT(ItemParse_align, alignment)
// Source RVA: 0x30059800
PARSE_ITEM_INT(ItemParse_textalign, textalignment)
// Source RVA: 0x30059820
PARSE_ITEM_FLOAT(ItemParse_textalignx, textalignx)
// Source RVA: 0x30059840
PARSE_ITEM_FLOAT(ItemParse_textaligny, textaligny)
// Source RVA: 0x30059860
PARSE_ITEM_FLOAT(ItemParse_textscale, textscale)
// Source RVA: 0x30059880
PARSE_ITEM_INT(ItemParse_textstyle, textStyle)
// Source RVA: 0x300598a0
PARSE_ITEM_INT(ItemParse_textfont, font)

// Source RVA: 0x300598c0
qboolean ItemParse_backcolor(itemDef_t *item, int handle)
{
    int i;
    float f;

    for (i = 0; i < 4; i++) {
        if (!PC_Float_Parse(handle, &f)) {
            return qfalse;
        }
        item->window.backColor[i] = f;
    }
    return qtrue;
}

// Source RVA: 0x30059910
qboolean ItemParse_forecolor(itemDef_t *item, int handle)
{
    int i;
    float f;

    for (i = 0; i < 4; i++) {
        if (!PC_Float_Parse(handle, &f)) {
            return qfalse;
        }
        item->window.foreColor[i] = f;
        item->window.flags |= WINDOW_FORECOLORSET;
    }
    return qtrue;
}
// Source RVA: 0x30059970
qboolean ItemParse_bordercolor(itemDef_t *item, int handle)
{
    int i;
    float f;

    for (i = 0; i < 4; i++) {
        if (!PC_Float_Parse(handle, &f)) {
            return qfalse;
        }
        item->window.borderColor[i] = f;
    }
    return qtrue;
}
// Source RVA: 0x300599c0
qboolean ItemParse_outlinecolor(itemDef_t *item, int handle) { return PC_Color_Parse(handle, item->window.outlineColor) != 0; }

// Source RVA: 0x300599e0
qboolean ItemParse_background(itemDef_t *item, int handle)
{
    const char *temp;

    if (!PC_String_Parse(handle, &temp)) {
        return qfalse;
    }
    item->window.background = DC->registerShaderNoMip(temp, item->loadMode);
    return qtrue;
}
// Source RVA: 0x30059a20
PARSE_ITEM_STRING(ItemParse_cinematic, window.cinematicName)

// Source RVA: 0x30059a40
qboolean ItemParse_doubleClick(itemDef_t *item, int handle)
{
    listBoxDef_t *list;
    Item_ValidateTypeData(item, handle);
    if (item->typeData == NULL) return qfalse;
    list = Item_GetListBoxDef(item);
    if (list == NULL) return qfalse;
    return PC_Script_Parse(handle, &list->doubleClick) != 0;
}
// Source RVA: 0x30059aa0
PARSE_ITEM_SCRIPT(ItemParse_onFocus, onFocus)
// Source RVA: 0x30059ac0
PARSE_ITEM_SCRIPT(ItemParse_leaveFocus, leaveFocus)
// Source RVA: 0x30059ae0
PARSE_ITEM_SCRIPT(ItemParse_mouseEnter, mouseEnter)
// Source RVA: 0x30059b00
PARSE_ITEM_SCRIPT(ItemParse_mouseExit, mouseExit)
// Source RVA: 0x30059b20
PARSE_ITEM_SCRIPT(ItemParse_mouseEnterText, mouseEnterText)
// Source RVA: 0x30059b40
PARSE_ITEM_SCRIPT(ItemParse_mouseExitText, mouseExitText)
// Source RVA: 0x30059b60
PARSE_ITEM_SCRIPT(ItemParse_action, action)
// Source RVA: 0x30059b80
PARSE_ITEM_SCRIPT(ItemParse_accept, accept)
// Source RVA: 0x30059ba0
PARSE_ITEM_FLOAT(ItemParse_special, special)
// Source RVA: 0x30059bc0
PARSE_ITEM_STRING(ItemParse_cvarTest, cvarTest)

// Source RVA: 0x30059be0
qboolean ItemParse_cvar(itemDef_t *item, int handle)
{
    editFieldDef_t *editPtr;

    Item_ValidateTypeData(item, handle);
    if (!PC_String_Parse(handle, &item->cvar)) {
        return qfalse;
    }
    /* 0x30059c15: the inlined Item_IsEditFieldDef chain skips other types
     * silently before Item_GetEditFieldDef is called. */
    if (item->typeData && Item_IsEditFieldDef(item)) {
        editPtr = Item_GetEditFieldDef(item);
        editPtr->minVal = -1;
        editPtr->maxVal = -1;
        editPtr->defVal = -1;
    }
    return qtrue;
}

// Source RVA: 0x30059c60
qboolean ItemParse_maxChars(itemDef_t *item, int handle)
{
    editFieldDef_t *editPtr;
    int maxChars;

    Item_ValidateTypeData(item, handle);
    if (!item->typeData) {
        return qfalse;
    }
    if (!PC_Int_Parse(handle, &maxChars)) {
        return qfalse;
    }
    editPtr = Item_GetEditFieldDef(item);
    if (!editPtr) {
        return qfalse;
    }
    editPtr->maxChars = maxChars;
    return qtrue;
}

// Source RVA: 0x30059cb0
qboolean Item_Parse_maxCharsGotoNext(itemDef_t *item, int handle)
{
    editFieldDef_t *editPtr;

    Item_ValidateTypeData(item, handle);
    if (!item->typeData) {
        return qfalse;
    }
    editPtr = Item_GetEditFieldDef(item);
    if (!editPtr) {
        return qfalse;
    }
    editPtr->maxCharsGotoNext = qtrue;
    return qtrue;
}

// Source RVA: 0x30059d20
qboolean ItemParse_maxPaintChars(itemDef_t *item, int handle)
{
    editFieldDef_t *editPtr;
    int maxChars;

    Item_ValidateTypeData(item, handle);
    if (!item->typeData) {
        return qfalse;
    }
    if (!PC_Int_Parse(handle, &maxChars)) {
        return qfalse;
    }
    editPtr = Item_GetEditFieldDef(item);
    if (!editPtr) {
        return qfalse;
    }
    editPtr->maxPaintChars = maxChars;
    return qtrue;
}

// Source RVA: 0x30059d70
qboolean ItemParse_cvarFloat(itemDef_t *item, int handle)
{
    editFieldDef_t *edit;
    Item_ValidateTypeData(item, handle);
    if (item->typeData == NULL) return qfalse;
    edit = (editFieldDef_t *)Item_GetEditFieldDef(item);
    if (edit == NULL) return qfalse;
    return PC_String_Parse(handle, &item->cvar) &&
           PC_Float_Parse(handle, &edit->defVal) &&
           PC_Float_Parse(handle, &edit->minVal) &&
           PC_Float_Parse(handle, &edit->maxVal);
}

#undef PARSE_ITEM_STRING
#undef PARSE_ITEM_SCRIPT
#undef PARSE_ITEM_INT
#undef PARSE_ITEM_FLOAT
#undef PARSE_MENU_STRING
#undef PARSE_MENU_SCRIPT
#undef PARSE_MENU_INT
#undef PARSE_MENU_FLOAT
