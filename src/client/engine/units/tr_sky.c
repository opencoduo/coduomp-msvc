/* Retail engine tr_sky translation unit (0x113c50..0x1161c0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define BACKEND_SKY_C_PIECE 2
#include "client/engine/renderer/backend_sky.c"
#undef BACKEND_SKY_C_PIECE
