#ifndef UI_SCRIPT_CVAR_BINDING_H
#define UI_SCRIPT_CVAR_BINDING_H

/* Retail cgame keeps one "ui_scriptMenuAllowResponse" (CG_DrawInformation,
 * CG_MapRestart and Script_ScriptMenuResponse share it), so the shared menu
 * script commands name the globals.c object. */
#define ui_scriptMenuAllowResponseCvarName "ui_scriptMenuAllowResponse"
#define UI_SCRIPT_MENU_ALLOW_RESPONSE_CVAR ui_scriptMenuAllowResponseCvarName

#endif
