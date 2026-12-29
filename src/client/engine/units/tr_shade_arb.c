/* Retail engine tr_shade_arb translation unit (0x11e470..0x11f590), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define BACKEND_SHADER_STAGE_C_PIECE 6
#include "client/engine/renderer/backend_shader_stage.c"
#undef BACKEND_SHADER_STAGE_C_PIECE
