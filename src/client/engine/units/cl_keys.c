/* Retail engine cl_keys translation unit (0x00d6d0..0x00f910), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define KEY_INPUT_C_PIECE 0
#include "client/engine/client/key_input.c"
#undef KEY_INPUT_C_PIECE
#include "client/engine/client/field_input.c"
#include "client/engine/client/command_completion.c"
#define CONSOLE_COMMANDS_C_PIECE 3
#include "client/engine/client/console_commands.c"
#undef CONSOLE_COMMANDS_C_PIECE
#define KEY_INPUT_C_PIECE 5
#include "client/engine/client/key_input.c"
#undef KEY_INPUT_C_PIECE
