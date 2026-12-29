/* Retail cgame cg_consolecmds translation unit: the module units in retail address order. */
#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"
/* Source: uo_cgame_mp_x86.dll 0x30134cdc; reset after CG_LoadHud_f reloads HUD menus. */
int32_t cg_loadHudState = 0;
#include "client/cgame/module/cg_tcmd_f.c"
#include "client/cgame/functions/recovered_weapon_score_cvar_leaves.c"
#include "client/cgame/module/cg_printvieworiginandspin_f.c"
#include "client/cgame/functions/cg_scoresup_f.c"
#include "client/cgame/module/console_command_leaves.c"
#include "client/cgame/module/cg_fade_f.c"
#include "client/cgame/module/cg_shellshock_f.c"
#include "client/cgame/module/cg_shellshock_load_f.c"
#include "client/cgame/module/cg_shellshock_save_f.c"
#include "client/cgame/functions/recovered_cgame_ui_state_leaves.c"
#include "client/cgame/module/cg_voicechat_f.c"
#include "client/cgame/module/cg_teamvoicechat_f.c"
/* Quake 3 cg_consolecmds.c defines its command table just before
 * CG_ConsoleCommand: its names follow CG_TeamVoiceChat_f's strings in retail
 * .rdata (0x30076780..0x3007689f, "mr" first). */
/* Source: uo_cgame_mp_x86.dll 0x30071780 (.rdata) — the cgame client console-command
 * dispatch table (25 entries + NULL terminator, 8-byte stride). The mechanical
 * export split this array into three g_const_u32_* symbols (0x30071780/84/88);
 * they are superseded here by the real cg_consoleCommands[] array. Command names
 * live in .rdata; handlers are provisional (declared in globals.h). The "mr" entry
 * (0x30071840) has a NULL handler, which is why CG_ConsoleCommand null-checks the
 * function pointer before calling. Consumed by CG_ConsoleCommand (0x300178c0) and
 * registered/removed by CG_InitConsoleCommands (0x30017920). */
const consoleCommand_t cg_consoleCommands[] = {
    { "viewpos", CG_Viewpos_f },
    { "+scores", CG_ScoresDown_f },
    { "-scores", CG_ScoresUp_f },
    { "sizeup", CG_SizeUp_f },
    { "sizedown", CG_SizeDown_f },
    { "weapnext", CG_NextWeapon_f },
    { "weapprev", CG_PrevWeapon_f },
    { "weapalt", CG_AltWeapon_f },
    { "weaponslot", CG_WeaponSlot_f },
    { "tcmd", CG_TargetCommand_f },
    { "loadhud", CG_LoadHud_f },
    { "fade", CG_Fade_f },
    { "fxSetTestPosition", CG_FxSetTestPosition },
    { "fxTest", CG_FxTest },
    { "fxRestart", CG_FxRestart },
    { "cg_shellshock", CG_ShellShock_f },
    { "cg_shellshock_load", CG_ShellShock_Load_f },
    { "cg_shellshock_save", CG_ShellShock_Save_f },
    { "tell_target", CG_TellTarget_f },
    { "mp_QuickMessage", CG_QuickMessage_f },
    { "mp_quickmap", CG_QuickMap_f },
    { "VoiceChat", CG_VoiceChat_f },
    { "VoiceTeamChat", CG_TeamVoiceChat_f },
    { "mp_Purchase", CG_Purchase_f },
    { "mr", NULL },     /* registered name-only; NULL handler */
    { NULL, NULL }
};
#include "client/cgame/module/cg_consolecommand.c"
#include "client/cgame/module/cg_initconsolecommands.c"
