/* Retail engine win_syscon translation unit (0x06e4f0..0x06f9a0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define SYSTEM_CONSOLE_C_PIECE 1
#include "client/engine/system_console.c"
#undef SYSTEM_CONSOLE_C_PIECE
