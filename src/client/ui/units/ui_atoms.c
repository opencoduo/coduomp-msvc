/* Retail ui ui_atoms translation unit: the module units in retail address order. */
#include "client/ui/module/ui_globals.h"

/* Quake 3 ui_atoms.c's newUI flag: retail keeps the unreferenced
 * explicit-zero global at 0x401c46a0, between q_shared's and ui_main's
 * explicit-zero objects. */
qboolean newUI = qfalse;

/* Quake 3 Team Arena ui_atoms.c's m_entersound, defined beside newUI and
 * never read there either. A C tentative definition: a COMMON of the
 * ui_atoms group, which follows ui_gameinfo's after ui_main's cvars; it is
 * the last dword of retail's .bss (0x4023b4f8). */
qboolean m_entersound;

#include "client/ui/common/com_dprintf.c"
#include "client/ui/common/com_print.c"
#include "client/ui/module/ui_test.c"
#include "client/ui/module/ui_console.c"
#include "client/ui/common/ui_cvar_variable_string.c"
#include "client/ui/menu/ui_cache.c"
#include "client/ui/module/ui_consolecommand.c"
#include "client/ui/module/ui_empty_callback_400079c0.c"
#include "client/ui/common/ui_adjust_from_640.c"
#include "client/ui/render/ui_draw_named_pic.c"
#include "client/ui/render/ui_draw_handle_pic.c"
#include "client/ui/render/ui_rect_primitives.c"
#include "client/ui/render/ui_cursor_in_rect.c"
