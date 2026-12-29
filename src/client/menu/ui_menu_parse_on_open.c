/* MenuParse_onOpen: retail cgame ui_shared (split from ui_parse_direct_handlers.c). */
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

// Source RVA: 0x3005a630
PARSE_MENU_SCRIPT(MenuParse_onOpen, onOpen)
// Source RVA: 0x3005a650
PARSE_MENU_SCRIPT(MenuParse_onClose, onClose)
// Source RVA: 0x3005a670
PARSE_MENU_SCRIPT(MenuParse_onESC, onESC)
// Source RVA: 0x3005a690
PARSE_MENU_SCRIPT(MenuParse_onAnyKey, onKey[255])
// Source RVA: 0x3005a6b0
PARSE_MENU_INT(MenuParse_border, window.border)
// Source RVA: 0x3005a6d0
PARSE_MENU_FLOAT(MenuParse_borderSize, window.borderSize)

/* Q3 MenuParse colour handlers copy the handler argument to a menu local;
 * the dead argument slot then holds the parsed float (0x3005a704 lea ebx,
 * [esp+0x14]). */
// Source RVA: 0x3005a6f0
qboolean MenuParse_backcolor(menuDef_t *item, int handle)
{
    int i;
    float f;
    menuDef_t *menu = item;

    for (i = 0; i < 4; i++) {
        if (!PC_Float_Parse(handle, &f)) {
            return qfalse;
        }
        menu->window.backColor[i] = f;
    }
    return qtrue;
}

// Source RVA: 0x3005a740
qboolean MenuParse_forecolor(menuDef_t *menu, int handle)
{
    int i;
    float f;

    for (i = 0; i < 4; i++) {
        if (!PC_Float_Parse(handle, &f)) {
            return qfalse;
        }
        menu->window.foreColor[i] = f;
        menu->window.flags |= WINDOW_FORECOLORSET;
    }
    return qtrue;
}
// Source RVA: 0x3005a7a0
qboolean MenuParse_bordercolor(menuDef_t *item, int handle)
{
    int i;
    float f;
    menuDef_t *menu = item;

    for (i = 0; i < 4; i++) {
        if (!PC_Float_Parse(handle, &f)) {
            return qfalse;
        }
        menu->window.borderColor[i] = f;
    }
    return qtrue;
}
// Source RVA: 0x3005a7f0
qboolean MenuParse_focuscolor(menuDef_t *item, int handle)
{
    int i;
    float f;
    menuDef_t *menu = item;

    for (i = 0; i < 4; i++) {
        if (!PC_Float_Parse(handle, &f)) {
            return qfalse;
        }
        menu->focusColor[i] = f;
    }
    return qtrue;
}
// Source RVA: 0x3005a840
qboolean MenuParse_disablecolor(menuDef_t *item, int handle)
{
    int i;
    float f;
    menuDef_t *menu = item;

    for (i = 0; i < 4; i++) {
        if (!PC_Float_Parse(handle, &f)) {
            return qfalse;
        }
        menu->disableColor[i] = f;
    }
    return qtrue;
}
// Source RVA: 0x3005a890
qboolean MenuParse_outlinecolor(menuDef_t *menu, int handle) { return PC_Color_Parse(handle, menu->window.outlineColor) != 0; }

// Source RVA: 0x3005a8b0
qboolean MenuParse_background(menuDef_t *menu, int handle)
{
    const char *temp;

    if (!PC_String_Parse(handle, &temp)) {
        return qfalse;
    }
    menu->window.background = DC->registerShaderNoMip(temp, menu->loadMode);
    return qtrue;
}
// Source RVA: 0x3005a8f0
PARSE_MENU_STRING(MenuParse_cinematic, window.cinematicName)

// Source RVA: 0x3005a910
qboolean MenuParse_ownerdrawFlag(menuDef_t *menu, int handle)
{
    int flag;
    if (!PC_Int_Parse(handle, &flag)) return qfalse;
    menu->window.ownerDrawFlags |= flag;
    return qtrue;
}
// Source RVA: 0x3005a940
PARSE_MENU_INT(MenuParse_ownerdraw, window.ownerDraw)

// Source RVA: 0x3005a960
qboolean MenuParse_popup(menuDef_t *menu, int handle) { (void)handle; menu->window.flags |= WINDOW_MODAL; return qtrue; }
// Source RVA: 0x3005a980
qboolean MenuParse_outOfBounds(menuDef_t *menu, int handle) { (void)handle; menu->window.flags |= WINDOW_OOB_CLICK; return qtrue; }
// Source RVA: 0x3005a9a0
PARSE_MENU_STRING(MenuParse_soundLoop, soundName)
// Source RVA: 0x3005a9c0
PARSE_MENU_FLOAT(MenuParse_fadeClamp, fadeClamp)
// Source RVA: 0x3005a9e0
PARSE_MENU_FLOAT(MenuParse_fadeAmount, fadeAmount)
// Source RVA: 0x3005aa00
PARSE_MENU_FLOAT(MenuParse_fadeInAmount, fadeInAmount)
// Source RVA: 0x3005aa20
PARSE_MENU_INT(MenuParse_fadeCycle, fadeCycle)

#undef PARSE_ITEM_STRING
#undef PARSE_ITEM_SCRIPT
#undef PARSE_ITEM_INT
#undef PARSE_ITEM_FLOAT
#undef PARSE_MENU_STRING
#undef PARSE_MENU_SCRIPT
#undef PARSE_MENU_INT
#undef PARSE_MENU_FLOAT
