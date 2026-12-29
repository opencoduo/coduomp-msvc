/* Script_FadeOut: retail cgame ui_shared (split from ui_menu_visibility.c). */
#include "ui_runtime.h"

#include "ui_parse.h"

#include <stddef.h>
#include <stdint.h>

void Script_FadeOut(itemDef_t *item, char **arguments)
{
    const char *name;

    if (String_Parse(arguments, &name)) {
        Menu_FadeItemByName(item->parent, name, qtrue);
    }
}
