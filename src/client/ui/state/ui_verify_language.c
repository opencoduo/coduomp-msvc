#include "../module/ui_functions.h"
#include "reference_client_crt.h"

enum {
    UI_LANGUAGE_BUFFER_SIZE = 8,
    UI_LANGUAGE_COPY_SIZE = 7
};

// Source: uo_ui_mp_x86.dll 0x4000bef0..0x4000c002
// Exact same-module PPC symbol: UI_VerifyLanguage.
void UI_VerifyLanguage(void)
{
    char uiLanguage[UI_LANGUAGE_BUFFER_SIZE];
    char clientLanguage[UI_LANGUAGE_BUFFER_SIZE];
    int32_t verifiedLanguage;

    /* Each copy is strncpy(dst, src, 7) + dst[7] = 0: 7 characters
     * survive. */
    /* Retail (0xbef0) clears each buffer's first byte before its copy. */
    clientLanguage[0] = '\0';
    Q_strncpyz(clientLanguage, UI_Cvar_VariableString("cl_language"),
               UI_LANGUAGE_COPY_SIZE + 1);

    uiLanguage[0] = '\0';
    Q_strncpyz(uiLanguage, UI_Cvar_VariableString("ui_language"),
               UI_LANGUAGE_COPY_SIZE + 1);

    verifiedLanguage =
        trap_VerifyLanguageSelection(coduo_crt_atoi(uiLanguage));
    if (verifiedLanguage != coduo_crt_atoi(uiLanguage)) {
        Q_strncpyz(uiLanguage, va("%i", verifiedLanguage),
                   UI_LANGUAGE_COPY_SIZE + 1);
        trap_Cvar_Set("ui_language", uiLanguage);
    }

    /* 0x4000bfba..0x4000bfd3 converts the UI copy first, then the client
     * copy (left operand first). */
    if (coduo_crt_atoi(uiLanguage) != coduo_crt_atoi(clientLanguage)) {
        trap_Cvar_Set("ui_languagechanged", "1");
    } else {
        trap_Cvar_Set("ui_languagechanged", "0");
    }
}
