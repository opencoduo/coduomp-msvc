/* Retail engine tr_vertexprog translation unit (0x1171f0..0x117410), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define RENDERER_SHADER_LIFECYCLE_C_PIECE 2
#include "client/engine/renderer/renderer_shader_lifecycle.c"
#undef RENDERER_SHADER_LIFECYCLE_C_PIECE
