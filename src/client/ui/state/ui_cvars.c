#include "../module/ui_functions.h"
#include "../module/ui_globals.h"

// Source: uo_ui_mp_x86.dll 0x400113b0..0x400113ec
// Same-module PPC symbol: UI_RegisterCvars.
void UI_RegisterCvars(void)
{
    int32_t index;

    for (index = 0; index < ui_cvarCount; ++index) {
        cvarTable_t *entry = &ui_cvarTable[index];

        trap_Cvar_Register(entry->vmCvar, entry->cvarName,
                           entry->defaultString, entry->cvarFlags);
    }
}

// Source: uo_ui_mp_x86.dll 0x400113f0..0x40011420
// Same-module PPC symbol: UI_UpdateCvars.
void UI_UpdateCvars(void)
{
    int i;
    cvarTable_t *cv;

    for (i = 0, cv = ui_cvarTable; i < ui_cvarCount; i++, cv++) {
        trap_Cvar_Update(cv->vmCvar);
    }
}
