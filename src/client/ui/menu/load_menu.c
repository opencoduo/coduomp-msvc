#include "../module/ui_functions.h"
#include "reference_client_crt.h"

#include <string.h>

enum {
    UI_MENU_DIRECTORY_SIZE = 256
};

// Source: uo_ui_mp_x86.dll 0x40009580..0x40009750
// Exact same-module PPC symbol and call graph: Load_Menu.
qboolean Load_Menu(int32_t sourceHandle, int32_t loadMode)
{
    pc_token_t token;

    if (!trap_PC_ReadToken(sourceHandle, &token)) {
        return qfalse;
    }
    if (token.string[0] != '{') {
        return qfalse;
    }

    while (1) {
        int32_t languageIndex;

        if (!trap_PC_ReadToken(sourceHandle, &token)) {
            return qfalse;
        }
        if (token.string[0] == '\0') {
            return qfalse;
        }
        if (token.string[0] == '}') {
            return qtrue;
        }

        languageIndex =
            coduo_crt_atoi(UI_Cvar_VariableString("cl_language"));
        if (languageIndex != 0) {
            char directory[UI_MENU_DIRECTORY_SIZE];
            const char *basename;
            const char *localizedDirectory;
            const char *localizedFilename;

            Com_StripFilename(token.string, directory);
            basename = Com_SkipPath(token.string);
            localizedDirectory = va("%s%s/", directory,
                                    trap_GetLanguagename(languageIndex));
            localizedFilename = va("%s%s", localizedDirectory, basename);
            if (UI_ParseMenu(localizedFilename, loadMode)) {
                continue;
            }
        }
        UI_ParseMenu(token.string, loadMode);
    }
}
