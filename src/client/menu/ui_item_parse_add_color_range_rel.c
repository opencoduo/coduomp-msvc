/* ItemParse_addColorRangeRel: retail cgame ui_shared (split from ui_parse_direct_handlers.c). */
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

// Source RVA: 0x3005a1a0
qboolean ItemParse_addColorRangeRel(itemDef_t *item, int handle) { return ParseColorRange(handle, 1, item); }
// Source RVA: 0x3005a1c0
qboolean ItemParse_addColorRange(itemDef_t *item, int handle) { return ParseColorRange(handle, 0, item); }

// Source RVA: 0x3005a1e0
qboolean ItemParse_ownerdrawFlag(itemDef_t *item, int handle)
{
    int flag;
    if (!PC_Int_Parse(handle, &flag)) return qfalse;
    item->window.ownerDrawFlags |= flag;
    return qtrue;
}

// Source RVA: 0x3005a210
qboolean ItemParse_enableCvar(itemDef_t *item, int handle)
{
    if (PC_Script_Parse(handle, &item->enableCvar)) {
        item->cvarFlags = ITEM_CVAR_ENABLE;
        return qtrue;
    }
    return qfalse;
}

// Source RVA: 0x3005a240
qboolean ItemParse_disableCvar(itemDef_t *item, int handle)
{
    if (PC_Script_Parse(handle, &item->enableCvar)) {
        item->cvarFlags = ITEM_CVAR_DISABLE;
        return qtrue;
    }
    return qfalse;
}

// Source RVA: 0x3005a280
qboolean ItemParse_showCvar(itemDef_t *item, int handle)
{
    if (PC_Script_Parse(handle, &item->enableCvar)) {
        item->cvarFlags = ITEM_CVAR_SHOW;
        return qtrue;
    }
    return qfalse;
}

// Source RVA: 0x3005a2c0
qboolean ItemParse_hideCvar(itemDef_t *item, int handle)
{
    if (PC_Script_Parse(handle, &item->enableCvar)) {
        item->cvarFlags = ITEM_CVAR_HIDE;
        return qtrue;
    }
    return qfalse;
}

#undef PARSE_ITEM_STRING
#undef PARSE_ITEM_SCRIPT
#undef PARSE_ITEM_INT
#undef PARSE_ITEM_FLOAT
#undef PARSE_MENU_STRING
#undef PARSE_MENU_SCRIPT
#undef PARSE_MENU_INT
#undef PARSE_MENU_FLOAT
