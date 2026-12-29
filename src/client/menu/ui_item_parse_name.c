/* ItemParse_name: retail cgame ui_shared (split from ui_parse_direct_handlers.c). */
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

// Source RVA: 0x30058ef0
PARSE_ITEM_STRING(ItemParse_name, window.name)

// Source RVA: 0x30058f10
qboolean ItemParse_focusSound(itemDef_t *item, int handle)
{
    const char *temp;

    if (!PC_String_Parse(handle, &temp)) {
        return qfalse;
    }
    item->focusSound = DC->registerAsset(temp);
    return qtrue;
}
// Source RVA: 0x30058f50
PARSE_ITEM_STRING(ItemParse_text, text)

#undef PARSE_ITEM_STRING
#undef PARSE_ITEM_SCRIPT
#undef PARSE_ITEM_INT
#undef PARSE_ITEM_FLOAT
#undef PARSE_MENU_STRING
#undef PARSE_MENU_SCRIPT
#undef PARSE_MENU_INT
#undef PARSE_MENU_FLOAT
