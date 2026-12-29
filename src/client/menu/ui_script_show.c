/* Script_Show: retail cgame ui_shared (split from ui_menu_visibility.c). */
#include "ui_runtime.h"

#include "ui_parse.h"

#include <stddef.h>
#include <stdint.h>

void Script_Show(itemDef_t *item, char **arguments)
{
    const char *name;

    if (String_Parse(arguments, &name)) {
        Menu_ShowItemByName(item->parent, name, qtrue);
    }
}

void Script_Hide(itemDef_t *item, char **arguments)
{
    const char *name;

    if (String_Parse(arguments, &name)) {
        Menu_ShowItemByName(item->parent, name, qfalse);
    }
}
