/* Retail engine cl_ui translation unit (0x01a460..0x01c3d0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define UI_CLIENT_STATE_C_PIECE 1
#include "client/engine/ui/ui_client_state.c"
#undef UI_CLIENT_STATE_C_PIECE
#define SERVER_BROWSER_C_PIECE 4
#include "client/engine/client/server_browser.c"
#undef SERVER_BROWSER_C_PIECE
#define UI_CLIENT_STATE_C_PIECE 2
#include "client/engine/ui/ui_client_state.c"
#undef UI_CLIENT_STATE_C_PIECE
#define KEY_INPUT_C_PIECE 6
#include "client/engine/client/key_input.c"
#undef KEY_INPUT_C_PIECE
#define UI_CLIENT_STATE_C_PIECE 3
#include "client/engine/ui/ui_client_state.c"
#undef UI_CLIENT_STATE_C_PIECE
#include "client/engine/ui/ui_syscalls.c"
#include "client/engine/ui/ui_shutdown.c"
#include "client/engine/ui/ui_module_loader.c"
