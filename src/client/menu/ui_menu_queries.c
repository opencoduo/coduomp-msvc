#include "ui_runtime.h"

#include "qcommon/q_string.h"
#include "ui_menu_globals.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { MENU_NAME_COMPARE_LIMIT = 99999 };

int32_t Menu_ItemsMatchingGroup(menuDef_t *menu, const char *name)
{
    int32_t i;
    int32_t count = 0;
    char *pdest;
    int32_t wildcard = -1;

    /* 0x30051186..0x300511ab: a '*' in the name turns the compares into
     * prefix compares of that length. */
    pdest = strstr(name, "*");
    if (pdest) {
        wildcard = (int32_t)(pdest - name);
    }

    for (i = 0; i < menu->itemCount; i++) {
        if (wildcard != -1) {
            /* The prefix compare dereferences window.name without a null check. */
            if (Q_strncmp(menu->items[i]->window.name, name, wildcard) == 0 ||
                (menu->items[i]->window.group && Q_strncmp(menu->items[i]->window.group, name, wildcard) == 0)) {
                count++;
            }
        } else {
            if (Q_stricmp(menu->items[i]->window.name, name) == 0 ||
                (menu->items[i]->window.group && Q_stricmp(menu->items[i]->window.group, name) == 0)) {
                count++;
            }
        }
    }
    return count;
}

itemDef_t *Menu_GetMatchingItemByNumber(menuDef_t *menu, const char *name, int32_t index)
{
    int32_t i;
    int32_t count = 0;
    char *pdest;
    int32_t wildcard = -1;

    pdest = strstr(name, "*");
    if (pdest) {
        wildcard = (int32_t)(pdest - name);
    }

    for (i = 0; i < menu->itemCount; i++) {
        if (wildcard != -1) {
            if (Q_strncmp(menu->items[i]->window.name, name, wildcard) == 0 ||
                (menu->items[i]->window.group && Q_strncmp(menu->items[i]->window.group, name, wildcard) == 0)) {
                if (count == index) {
                    return menu->items[i];
                }
                count++;
            }
        } else {
            if (Q_stricmp(menu->items[i]->window.name, name) == 0 ||
                (menu->items[i]->window.group && Q_stricmp(menu->items[i]->window.group, name) == 0)) {
                if (count == index) {
                    return menu->items[i];
                }
                count++;
            }
        }
    }
    return NULL;
}
