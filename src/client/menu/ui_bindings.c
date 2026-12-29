#include "ui_runtime.h"

#include "qcommon/q_string.h"

#include <string.h>

extern displayContextDef_t *DC;

enum {
    UI_BINDING_SCAN_BUFFER_SIZE = 256,
    UI_BINDING_TEXT_SIZE = 128,
    UI_BINDING_KEY_TEXT_SIZE = 32,
    UI_LOCALIZED_BINDING_TEXT_SIZE = 256,
    UI_KEYS_PER_BINDING = 2,
    UI_UNBOUNDED_STRING_COMPARE = 99999
};

#define UI_KEY_UNBOUND ((int32_t)-1)

/*
 * Complete stock controls-binding core shared by the two client DLLs.
 * Every retained Windows pair below agrees instruction for instruction apart
 * from relocations to the module's DC pointer, table, strings, and callees:
 *
 *                               cgame       UI
 * Controls_GetKeyAssignment     0x300566f0  0x40018250
 * Controls_GetConfig            0x30056790  0x400182f0
 * Controls_SetConfig            0x300567d0  0x40018330
 * Controls_SetDefaults          0x30056830  0x40018390
 * BindingIDFromName             0x30056850  0x400183b0
 * BindingFromName               0x300568a0  0x40018400
 * GetCommandHasBinding          0x30056a10  0x40018570
 * Key_GetKeysForCommand         0x30056a60  0x400185c0
 * GetKeyBindingLocalizedString  0x30056b40  0x400186a0
 *
 * The paired PE tables also contain the same 55 records in the same order,
 * with the same 0x18-byte i386 layout and initializer values.  Supporting Mac
 * symbols retain the canonical Controls_GetConfig, BindingFromName, and other
 * source names; these replace the cgame reconstruction-only
 * UI_UpdateKeyBindingCache, UI_FindBindingIndex, and CG_KeyBindingText names.
 */
bind_t g_bindings[CONTROL_BINDING_COUNT] = {
    { "+scores", { -1, -1, -1 }, -1, 0 },
    { "+speed", { 201, -1, -1 }, -1, 0 },
    { "+forward", { 119, -1, -1 }, -1, 0 },
    { "+back", { 115, -1, -1 }, -1, 0 },
    { "+moveleft", { 44, -1, -1 }, -1, 0 },
    { "+moveright", { 46, -1, -1 }, -1, 0 },
    { "+moveup", { 32, -1, -1 }, -1, 0 },
    { "+movedown", { 99, -1, -1 }, -1, 0 },
    { "+left", { 156, -1, -1 }, -1, 0 },
    { "+right", { 157, -1, -1 }, -1, 0 },
    { "+strafe", { 158, -1, -1 }, -1, 0 },
    { "+lookup", { 163, -1, -1 }, -1, 0 },
    { "+lookdown", { 162, -1, -1 }, -1, 0 },
    { "+mlook", { 47, -1, -1 }, -1, 0 },
    { "centerview", { 166, -1, -1 }, -1, 0 },
    { "+attack", { 159, -1, -1 }, -1, 0 },
    { "weapprev", { 205, -1, -1 }, -1, 0 },
    { "weapnext", { 206, -1, -1 }, -1, 0 },
    { "weapalt", { -1, -1, -1 }, -1, 0 },
    { "scoresUp", { -1, -1, -1 }, -1, 0 },
    { "scoresDown", { -1, -1, -1 }, -1, 0 },
    { "messagemode", { -1, -1, -1 }, -1, 0 },
    { "messagemode2", { -1, -1, -1 }, -1, 0 },
    { "messagemode3", { -1, -1, -1 }, -1, 0 },
    { "messagemode4", { -1, -1, -1 }, -1, 0 },
    { "+activate", { -1, -1, -1 }, -1, 0 },
    { "+reload", { -1, -1, -1 }, -1, 0 },
    { "help", { 167, -1, -1 }, -1, 0 },
    { "+leanleft", { -1, -1, -1 }, -1, 0 },
    { "+leanright", { -1, -1, -1 }, -1, 0 },
    { "vote yes", { -1, -1, -1 }, -1, 0 },
    { "vote no", { -1, -1, -1 }, -1, 0 },
    { "mp_QuickMessage", { -1, -1, -1 }, -1, 0 },
    { "mp_quickmap", { -1, -1, -1 }, -1, 0 },
    { "mp_purchase", { -1, -1, -1 }, -1, 0 },
    { "weaponslot primary", { 49, -1, -1 }, -1, 0 },
    { "weaponslot primaryb", { 50, -1, -1 }, -1, 0 },
    { "weaponslot pistol", { 51, -1, -1 }, -1, 0 },
    { "weaponslot grenade", { 52, -1, -1 }, -1, 0 },
    { "weaponslot smokegrenade", { 53, -1, -1 }, -1, 0 },
    { "weaponslot satchel", { 54, -1, -1 }, -1, 0 },
    { "weaponslot binocular", { 55, -1, -1 }, -1, 0 },
    { "+melee", { -1, -1, -1 }, -1, 0 },
    { "+prone", { -1, -1, -1 }, -1, 0 },
    { "lowerstance", { -1, -1, -1 }, -1, 0 },
    { "raisestance", { -1, -1, -1 }, -1, 0 },
    { "togglecrouch", { -1, -1, -1 }, -1, 0 },
    { "toggleprone", { -1, -1, -1 }, -1, 0 },
    { "goprone", { -1, -1, -1 }, -1, 0 },
    { "gocrouch", { -1, -1, -1 }, -1, 0 },
    { "+gostand", { -1, -1, -1 }, -1, 0 },
    { "toggle cl_run", { -1, -1, -1 }, -1, 0 },
    { "+sprint", { -1, -1, -1 }, -1, 0 },
    { "screenshot", { -1, -1, -1 }, -1, 0 },
    { "screenshotJPEG", { -1, -1, -1 }, -1, 0 }
};


char g_nameBind1[UI_BINDING_TEXT_SIZE];
char g_nameBind2[UI_BINDING_TEXT_SIZE];

void Controls_GetKeyAssignment(const char *command, int32_t keys[2])
{
    int count;
    int j;
    char b[256];

    keys[0] = keys[1] = -1;
    count = 0;

    for (j = 0; j < 256; j++) {
        DC->getBindingBuf(j, b, 256);
        if (*b == 0) {
            continue;
        }
        if (!Q_stricmp(b, command)) {
            keys[count] = j;
            count++;
            if (count == 2) {
                break;
            }
        }
    }
}

void Controls_GetConfig(void)
{
    int32_t index;

    for (index = 0; index < CONTROL_BINDING_COUNT; ++index) {
        int32_t keys[UI_KEYS_PER_BINDING];

        Controls_GetKeyAssignment(g_bindings[index].command, keys);
        g_bindings[index].bind1 = keys[0];
        g_bindings[index].bind2 = keys[1];
    }
}

void Controls_SetConfig(void)
{
    int32_t index;

    /* iterate each command, get its numeric binding */
    for (index = 0; index < CONTROL_BINDING_COUNT; index++) {
        if (g_bindings[index].bind1 != -1) {
            DC->setBinding(g_bindings[index].bind1, g_bindings[index].command);
            if (g_bindings[index].bind2 != -1)
                DC->setBinding(g_bindings[index].bind2, g_bindings[index].command);
        }
    }

    DC->executeText(EXEC_APPEND, "in_restart\n");
}

void Controls_SetDefaults(void)
{
    int32_t index;

    /* Q3 bind_t: defaultKeys[0..2] are id, defaultbind1 and defaultbind2
     * (+0x04/+0x08/+0x0c); 0x30056830 copies +0x08/+0x0c into bind1/bind2. */
    for (index = 0; index < CONTROL_BINDING_COUNT; ++index) {
        g_bindings[index].bind1 = g_bindings[index].defaultKeys[1];
        g_bindings[index].bind2 = g_bindings[index].defaultKeys[2];
    }
}

int32_t BindingIDFromName(const char *command)
{
    int32_t index;

    /* Q3 ui_shared.c: Q_stricmp(name, g_bindings[i].command), inlined with
     * its two NULL tests (0x30056860). */
    for (index = 0; index < CONTROL_BINDING_COUNT; ++index) {
        if (Q_stricmp(command, g_bindings[index].command) == 0) {
            return index;
        }
    }
    return -1;
}

/* Q3 ui_shared.c BindingFromName with localized key names; the copies are
 * unbounded strcpy/strcat (0x300568a0). */
const char *BindingFromName(const char *command, qboolean firstKeyOnly)
{
    int i, b1, b2;

    /* iterate each command, set its default binding */
    for (i = 0; i < CONTROL_BINDING_COUNT; i++) {
        if (Q_stricmp(command, g_bindings[i].command) == 0) {
            b1 = g_bindings[i].bind1;
            if (b1 == -1) {
                break;
            }
            DC->keynumToStringBuf(b1, g_nameBind1, UI_BINDING_KEY_TEXT_SIZE);
            strcpy(g_nameBind1, DC->getLocalizedString(g_nameBind1));

            b2 = g_bindings[i].bind2;
            if (b2 != -1 && !firstKeyOnly) {
                DC->keynumToStringBuf(b2, g_nameBind2, UI_BINDING_KEY_TEXT_SIZE);
                strcpy(g_nameBind2, DC->getLocalizedString(g_nameBind2));
                strcat(g_nameBind1, va(" %s ", DC->getLocalizedString("KEY_OR")));
                strcat(g_nameBind1, g_nameBind2);
            }
            return g_nameBind1;
        }
    }
    strcpy(g_nameBind1, DC->getLocalizedString("KEY_UNBOUND"));
    return g_nameBind1;
}

qboolean GetCommandHasBinding(const char *command)
{
    int i;

    for (i = 0; i < CONTROL_BINDING_COUNT; i++) {
        if (Q_stricmp(command, g_bindings[i].command) == 0) {
            if (g_bindings[i].bind1 != -1) {
                return qtrue;
            }
            break;
        }
    }
    return qfalse;
}

/* 0x30056a60: both result pointers are published before the binding lookup;
 * the unbound text is a literal copy. The Mac cgame names this body
 * GetKeyBindings(command, first, second) (GetKeyBindingLocalizedString calls
 * it); the rename is blocked because the fitted static spellings below hash
 * by the enclosing function name. Parameter order from Mac. */
int32_t Key_GetKeysForCommand(const char *command, char **firstKeyName, char **secondKeyName)
{
    /* Unit-local key-name buffers; their names are unknown, and these
     * spellings reproduce retail's name-hashed .bss slots. */
    static char keyNameBuffer_1[UI_KEY_NAME_BUFFER_SIZE];
    static char secondKeyStrBuf[UI_KEY_NAME_BUFFER_SIZE];
    int i;
    int count;

    keyNameBuffer_1[0] = 0;
    *firstKeyName = keyNameBuffer_1;
    secondKeyStrBuf[0] = 0;
    *secondKeyName = secondKeyStrBuf;

    for (i = 0; i < CONTROL_BINDING_COUNT; i++) {
        if (Q_stricmp(command, g_bindings[i].command) == 0) {
            if (g_bindings[i].bind1 == -1) {
                break;
            }
            count = 1;
            DC->keynumToStringBuf(g_bindings[i].bind1, keyNameBuffer_1, UI_KEY_NAME_BUFFER_SIZE);
            if (g_bindings[i].bind2 != -1) {
                count = 2;
                DC->keynumToStringBuf(g_bindings[i].bind2, secondKeyStrBuf, UI_KEY_NAME_BUFFER_SIZE);
            }
            return count;
        }
    }
    strcpy(keyNameBuffer_1, "KEY_UNBOUND");
    return 0;
}

int32_t GetKeyBindingLocalizedString(const char *command, char **bindingTextOut)
{
    /* The result buffer's name is unknown; retStr reproduces retail's
     * name-hashed .bss slot. */
    static char retStr[UI_LOCALIZED_BINDING_TEXT_SIZE];
    char *firstKeyName;
    char *secondKeyName;
    const char *translated;
    int keyCount;

    *bindingTextOut = retStr;
    keyCount = Key_GetKeysForCommand(command, &firstKeyName, &secondKeyName);
    if (keyCount) {
        /* 0x30056b7e/0x30056bfd: each key name is copied by its own strcpy
         * or strcat in an if/else, not through a selected pointer. */
        translated = DC->translateString(firstKeyName);
        if (translated) {
            strcpy(retStr, translated);
        } else {
            strcpy(retStr, firstKeyName);
        }
        if (keyCount > 1) {
            strcat(retStr, va(" %s ", DC->getLocalizedString("KEY_OR")));
            translated = DC->translateString(secondKeyName);
            if (translated) {
                strcat(retStr, translated);
            } else {
                strcat(retStr, secondKeyName);
            }
        }
    } else {
        strcpy(retStr, DC->getLocalizedString("KEY_UNBOUND"));
    }
    return keyCount;
}
