#include "../module/ui_functions.h"
#include "reference_client_crt.h"

#include <string.h>

#define UI_SCRIPT_MENU_DIRECTORY "ui_mp/scriptmenus/"
#define UI_SCRIPT_MENU_EXTENSION ".menu"

enum {
    UI_SCRIPT_MENU_PATH_SIZE = 256,
    UI_SCRIPT_MENU_NAME_MAX =
        UI_SCRIPT_MENU_PATH_SIZE -
        (sizeof(UI_SCRIPT_MENU_DIRECTORY) - 1) -
        sizeof(UI_SCRIPT_MENU_EXTENSION)
};

// Source: uo_ui_mp_x86.dll 0x40009400..0x40009577
// Exact same-module PPC symbol: Load_ScriptMenu.
qboolean Load_ScriptMenu(const char *menuName, int32_t loadMode)
{
    char menuPath[UI_SCRIPT_MENU_PATH_SIZE];
    int32_t languageIndex;

    /* Retail copies only the 19 literal bytes (0x40009406..0x40009455); an
     * initialised array would also zero the rest of the buffer. */
    strcpy(menuPath, UI_SCRIPT_MENU_DIRECTORY);
    strcat(menuPath, menuName);
    strcat(menuPath, UI_SCRIPT_MENU_EXTENSION);

    languageIndex =
        coduo_crt_atoi(UI_Cvar_VariableString("cl_language"));
    if (languageIndex != 0) {
        char directory[UI_SCRIPT_MENU_PATH_SIZE];
        const char *basename;
        const char *localizedDirectory;
        const char *localizedFilename;

        Com_StripFilename(menuPath, directory);
        basename = Com_SkipPath(menuPath);
        localizedDirectory = va("%s%s/", directory,
                                trap_GetLanguagename(languageIndex));
        localizedFilename = va("%s%s", localizedDirectory, basename);
        if (UI_ParseMenu(localizedFilename, loadMode)) {
            return qtrue;
        }
    }

    return UI_ParseMenu(menuPath, loadMode) != 0;
}

#undef UI_SCRIPT_MENU_EXTENSION
#undef UI_SCRIPT_MENU_DIRECTORY
