/* MenuParse_name: retail cgame ui_shared (split from ui_parse_direct_handlers.c). */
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

// Source RVA: 0x3005a550
/* Quake 3 MenuParse_name: the empty "main" test leaves no code, only the
 * unreferenced literal (cgame .rdata 0x3007b110). */
qboolean MenuParse_name(menuDef_t *menu, int handle)
{
    if (!PC_String_Parse(handle, &menu->window.name)) {
        return qfalse;
    }
    if (Q_stricmp(menu->window.name, "main") == 0) {
        // default main as having focus
    }
    return qtrue;
}
// Source RVA: 0x3005a570
PARSE_MENU_INT(MenuParse_fullscreen, fullScreen)

// Source RVA: 0x3005a590
qboolean MenuParse_rect(menuDef_t *menu, int handle)
{
    if (!PC_Rect_Parse(handle, &menu->window.rect)) {
        return qfalse;
    }
    return qtrue;
}
// Source RVA: 0x3005a5e0
PARSE_MENU_INT(MenuParse_style, window.style)

#undef PARSE_ITEM_STRING
#undef PARSE_ITEM_SCRIPT
#undef PARSE_ITEM_INT
#undef PARSE_ITEM_FLOAT
#undef PARSE_MENU_STRING
#undef PARSE_MENU_SCRIPT
#undef PARSE_MENU_INT
#undef PARSE_MENU_FLOAT
