/* Retail engine win_input translation unit (0x0699b0..0x06a720), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define SYSTEM_INPUT_C_PIECE 1
#include "client/engine/system_input.c"
#undef SYSTEM_INPUT_C_PIECE
