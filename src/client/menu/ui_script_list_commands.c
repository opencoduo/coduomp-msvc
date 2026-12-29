#include "ui_runtime.h"

#include "reference_client_crt.h"
#include "ui_parse.h"
#include "ui_script_cvar_binding.h"

/*
 * Complete list/automatic-update/script-response menu-command cluster.  The
 * authoritative Windows cgame/UI bodies are instruction-identical after
 * rebasing module-local strings, calls, and the display-context global:
 *
 *                                  cgame       UI
 * Script_AddListItem               0x30052570  0x400140c0
 * Script_GetAutoUpdate             0x30052610  0x40014160
 * Script_ScriptMenuResponse        0x30052620  0x40014170
 *
 * Script_ScriptMenuResponse uses the getConfigString callback at +0x74 in
 * both DLLs.  The former cgame spelling as a direct CG_ConfigString call was a
 * reconstruction error.  Both originals convert sv_serverId through the
 * common MSVC _ftol2 result path and consume its low dword.
 */

void Script_AddListItem(itemDef_t *item, char **arguments)
{
    const char *listName;
    const char *value;
    const char *name;
    itemDef_t *target;

    if (!String_Parse(arguments, &listName) ||
        !String_Parse(arguments, &value) ||
        !String_Parse(arguments, &name)) {
        return;
    }
    target = Menu_FindItemByName(item->parent, listName);
    if (target != NULL && target->special != 0.0f) {
        /* NOT_FROM_ORIGINAL_SOURCE: preserve this recovered boundary's validated input, state, and compatibility invariants. */
        DC->feederAddItem(target->special, name, coduo_crt_atoi(value));
    }
}

void Script_GetAutoUpdate(itemDef_t *item, char **arguments)
{
    (void)item;
    (void)arguments;

    /* NOT_FROM_ORIGINAL_SOURCE: preserve this recovered boundary's validated input, state, and compatibility invariants. */
    DC->getAutoUpdate();
}

void Script_ScriptMenuResponse(itemDef_t *item, char **args)
{
    const char *response;
    const char *menuName;
    int i;

    if (DC->getCVarValue(UI_SCRIPT_MENU_ALLOW_RESPONSE_CVAR) != 0) {
        if (String_Parse(args, &response)) {
            for (i = 0; i < 32; i++) {
                menuName = DC->getConfigString(1333 + i);
                if (menuName[0] && !Q_stricmp(item->parent->window.name, menuName)) {
                    break;
                }
            }
            if (i == 32) {
                i = -1;
            }
            DC->executeText(EXEC_APPEND, va("cmd mr %i %i %s\n", (int)DC->getCVarValue("sv_serverId"), i, response));
        }
    }
}
