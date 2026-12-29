#include "../module/ui_functions.h"
#include "../module/ui_globals.h"

#include <stddef.h>
#include <string.h>

// Source: uo_ui_mp_x86.dll 0x400577d8..0x40057bd7.

// Source: uo_ui_mp_x86.dll 0x40011740..0x40011841
// Exact same-module PPC symbol: UI_SafeTranslateString.
const char *UI_SafeTranslateString(const char *reference)
{
    static char temp[MAX_STRING_CHARS];
    const char *translation;

    translation = trap_SE_TranslateReference(reference);
    if (translation) {
        return translation;
    }

    if (ui_languagewarnings.integer) {
        if (ui_languagewarningsaserrors.integer) {
            Com_Error(ERR_LOCALIZATION, "Could not translate ui string \"%s\"", reference);
        } else {
            Com_Printf("^3WARNING: Could not translate ui string \"%s\"\n", reference);
        }
        /* Retail inlines strcpy/strcat into the 1024-byte buffer, unbounded
         * (as CG_SafeTranslateString_Internal in cgame). */
        strcpy(temp, "^1UNLOCALIZED(^7");
        strcat(temp, reference);
        strcat(temp, "^1)^7");
        return temp;
    }

    strcpy(temp, reference);
    return temp;
}
