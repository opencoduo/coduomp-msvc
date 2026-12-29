/* Retail engine tr_shade translation unit (0x0e9f70..0x0eed90), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define BACKEND_SHADER_STAGE_C_PIECE 1
#include "client/engine/renderer/backend_shader_stage.c"
#undef BACKEND_SHADER_STAGE_C_PIECE
#include "client/engine/renderer/backend_diagnostics.c"
#define RENDERER_VBO_C_PIECE 3
#include "client/engine/renderer/renderer_vbo.c"
#undef RENDERER_VBO_C_PIECE
#define BACKEND_SHADER_STAGE_C_PIECE 2
#include "client/engine/renderer/backend_shader_stage.c"
#undef BACKEND_SHADER_STAGE_C_PIECE
#define RENDERER_FOG_C_PIECE 3
#include "client/engine/renderer/renderer_fog.c"
#undef RENDERER_FOG_C_PIECE
#define BACKEND_SHADER_STAGE_C_PIECE 3
#include "client/engine/renderer/backend_shader_stage.c"
#undef BACKEND_SHADER_STAGE_C_PIECE
#define BACKEND_GEOMETRY_C_PIECE 1
#include "client/engine/renderer/backend_geometry.c"
#undef BACKEND_GEOMETRY_C_PIECE
