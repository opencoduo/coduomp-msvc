/* Retail engine gl_gamma translation unit (0x123c80..0x124060), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define PLATFORM_GAMMA_C_PIECE 2
#include "client/engine/renderer/platform_gamma.c"
#undef PLATFORM_GAMMA_C_PIECE
