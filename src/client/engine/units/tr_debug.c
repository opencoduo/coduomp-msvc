/* Retail engine tr_debug translation unit (0x0e6830..0x0e7e10), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "client/engine/renderer/renderer_debug.c"
#include "client/engine/renderer/renderer_immediate.c"
