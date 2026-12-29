/* Retail engine cvar translation unit (0x03d860..0x03ee70), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define Q_CVAR_C_PIECE 2
#include "qcommon/q_cvar.c"
#undef Q_CVAR_C_PIECE
