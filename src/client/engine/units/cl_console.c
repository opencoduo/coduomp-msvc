/* Retail engine cl_console translation unit (0x008ec0..0x00b530), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define CONSOLE_COMMANDS_C_PIECE 1
#include "client/engine/client/console_commands.c"
#undef CONSOLE_COMMANDS_C_PIECE
#define CONSOLE_CLEAR_C_PIECE 1
#include "client/engine/client/console_clear.c"
#undef CONSOLE_CLEAR_C_PIECE
#include "client/engine/client/console_resize.c"
#define CONSOLE_MESSAGE_WINDOW_C_PIECE 1
#include "client/engine/client/console_message_window.c"
#undef CONSOLE_MESSAGE_WINDOW_C_PIECE
#define CONSOLE_COMMANDS_C_PIECE 2
#include "client/engine/client/console_commands.c"
#undef CONSOLE_COMMANDS_C_PIECE
#define CONSOLE_MESSAGE_WINDOW_C_PIECE 2
#include "client/engine/client/console_message_window.c"
#undef CONSOLE_MESSAGE_WINDOW_C_PIECE
#include "client/engine/client/console_print.c"
#define CONSOLE_DRAW_SOLID_C_PIECE 1
#include "client/engine/client/console_draw_solid.c"
#undef CONSOLE_DRAW_SOLID_C_PIECE
#include "client/engine/client/console_draw_messages.c"
#define CONSOLE_DRAW_SOLID_C_PIECE 2
#include "client/engine/client/console_draw_solid.c"
#undef CONSOLE_DRAW_SOLID_C_PIECE
#include "client/engine/client/console_animation.c"
#include "client/engine/client/console_scroll.c"
#define CONSOLE_CLEAR_C_PIECE 2
#include "client/engine/client/console_clear.c"
#undef CONSOLE_CLEAR_C_PIECE
