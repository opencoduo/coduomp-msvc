/* Retail engine tr_shade_calc translation unit (0x1213e0..0x123c80), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define BACKEND_SHADER_STAGE_C_PIECE 7
#include "client/engine/renderer/backend_shader_stage.c"
#undef BACKEND_SHADER_STAGE_C_PIECE
