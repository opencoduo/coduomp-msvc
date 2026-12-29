#include "ui_runtime.h"

#include "ui_parse.h"

#include <stddef.h>

void Com_Printf(const char *format, ...);

/*
 * Complete menu-script navigation cluster.  Each authoritative Windows
 * cgame/UI pair is instruction-identical after rebasing image-local calls,
 * globals, constants, and the compiler's security-cookie storage:
 *
 *                              cgame       UI
 * Script_Open                  0x30051b20  0x40013670
 * Script_OpenForGameType       0x30051b50  0x400136a0
 * Script_CloseForGameType      0x30051bd0  0x40013720
 * Script_ConditionalOpen       0x30051c60  0x400137b0
 * Script_Close                 0x30051ce0  0x40013830
 * Script_InGameOpen            0x30051d10  0x40013860
 * Script_InGameClose           0x30051d50  0x400138a0
 *
 * The same-target bodies use the same branches, display-context callback
 * offsets, item/menu fields, token order, and 1,024-byte game-type buffer.
 */

void Script_Open(itemDef_t *item, char **arguments)
{
    const char *name;

    (void)item;
    if (!String_Parse(arguments, &name)) {
        return;
    }
    Menus_OpenByName(name);
}

void Script_OpenForGameType(itemDef_t *item, char **args)
{
    const char *name;
    char gametype[1024];

    if (String_Parse(args, &name)) {
        DC->getCVarString(item->cvar, gametype, sizeof(gametype));
        Menus_OpenByName(va(name, gametype));
    }
}

void Script_CloseForGameType(itemDef_t *item, char **args)
{
    const char *name;
    char gametype[1024];

    if (String_Parse(args, &name)) {
        DC->getCVarString(item->cvar, gametype, sizeof(gametype));
        Menus_CloseByName(va(name, gametype));
    }
}

void Script_ConditionalOpen(itemDef_t *item, char **args)
{
    const char *cvar;
    const char *name1;
    const char *name2;
    float val;

    if (String_Parse(args, &cvar) && String_Parse(args, &name1) && String_Parse(args, &name2)) {
        val = DC->getCVarValue(cvar);
        if (val == 0.f) {
            Menus_OpenByName(name2);
        } else {
            Menus_OpenByName(name1);
        }
    }
}

void Script_Close(itemDef_t *item, char **arguments)
{
    const char *name;

    (void)item;
    if (!String_Parse(arguments, &name)) {
        return;
    }
    Menus_CloseByName(name);
}

void Script_InGameOpen(itemDef_t *item, char **arguments)
{
    const char *name;

    (void)item;
    if (!String_Parse(arguments, &name)) {
        return;
    }
    /* NOT_FROM_ORIGINAL_SOURCE: preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (!DC->runningGame()) {
        return;
    }
    Menus_OpenByName(name);
}

void Script_InGameClose(itemDef_t *item, char **arguments)
{
    const char *name;

    (void)item;
    if (!String_Parse(arguments, &name)) {
        return;
    }
    /* NOT_FROM_ORIGINAL_SOURCE: preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (!DC->runningGame()) {
        return;
    }
    Menus_CloseByName(name);
}
