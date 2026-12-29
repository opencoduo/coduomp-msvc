/* Retail engine com_buildversion translation unit (0x001150..0x001180), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define COM_STARTUP_C_PIECE 1
#include "client/engine/com_startup.c"
#undef COM_STARTUP_C_PIECE
