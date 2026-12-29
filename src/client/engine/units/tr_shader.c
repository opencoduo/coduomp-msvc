/* Retail engine tr_shader translation unit (0x0f70f0..0x104730), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define RENDERER_SHADER_PARSE_C_PIECE 1
#include "client/engine/renderer/renderer_shader_parse.c"
#undef RENDERER_SHADER_PARSE_C_PIECE
#include "client/engine/renderer/renderer_static_model_shader.c"
#define RENDERER_SHADER_PARSE_C_PIECE 2
#include "client/engine/renderer/renderer_shader_parse.c"
#undef RENDERER_SHADER_PARSE_C_PIECE
#define RENDERER_TEXTURE_REMAP_C_PIECE 1
#include "client/engine/renderer/renderer_texture_remap.c"
#undef RENDERER_TEXTURE_REMAP_C_PIECE
#include "client/engine/renderer/renderer_shader_queries.c"
#define RENDERER_SHADER_PARSE_C_PIECE 3
#include "client/engine/renderer/renderer_shader_parse.c"
#undef RENDERER_SHADER_PARSE_C_PIECE
