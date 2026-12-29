/* Retail engine tr_shade_nv translation unit (0x11d5d0..0x11e470), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define RENDERER_VBO_C_PIECE 4
#include "client/engine/renderer/renderer_vbo.c"
#undef RENDERER_VBO_C_PIECE
#define BACKEND_SHADER_STAGE_C_PIECE 5
#include "client/engine/renderer/backend_shader_stage.c"
#undef BACKEND_SHADER_STAGE_C_PIECE
