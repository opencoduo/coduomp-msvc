#include "ui_runtime.h"

#include "ui_parse.h"

#include <string.h>

/*
 * Complete visual-property menu-command cluster.  The authoritative Windows
 * cgame/UI bodies are instruction-identical after rebasing module-local
 * strings, calls, and the display-context global:
 *
 *                                  cgame       UI
 * Script_SetColor                  0x300513f0  0x40012f10
 * Script_SetAsset                  0x300514c0  0x40012fe0
 * Script_SetBackground             0x300514e0  0x40013000
 * Script_SetTeamColor              0x30051590  0x400130b0
 * Script_SetItemColor              0x300515e0  0x40013100
 *
 * Both supporting Mac modules export all five canonical Script_* names.  In
 * particular, Script_SetAsset is not an Item_HandleSetAsset function in the
 * UI module: both Mac symbol tables name it Script_SetAsset, both Windows
 * command tables point directly at the body, and both Windows bodies merely
 * return with String_Parse's otherwise ignored value still in EAX.
 */

void Script_SetColor(itemDef_t *item, char **args)
{
    const char *name;
    int i;
    float f;
    vec4_t *out;

    if (String_Parse(args, &name)) {
        out = NULL;
        if (Q_stricmp(name, "backcolor") == 0) {
            out = &item->window.backColor;
            item->window.flags |= WINDOW_BACKCOLOR_SET;
        } else if (Q_stricmp(name, "forecolor") == 0) {
            out = &item->window.foreColor;
            item->window.flags |= WINDOW_FORECOLORSET;
        } else if (Q_stricmp(name, "bordercolor") == 0) {
            out = &item->window.borderColor;
        }

        if (out) {
            for (i = 0; i < 4; i++) {
                if (!Float_Parse(args, &f)) {
                    return;
                }
                (*out)[i] = f;
            }
        }
    }
}

void Script_SetAsset(itemDef_t *item, char **arguments)
{
    const char *discardedAsset;

    (void)item;
    (void)String_Parse(arguments, &discardedAsset);
}

void Script_SetBackground(itemDef_t *item, char **arguments)
{
    const char *background;

    if (!String_Parse(arguments, &background)) {
        return;
    }
    item->window.background =
        DC->registerShaderNoMip(background, item->loadMode);
}
