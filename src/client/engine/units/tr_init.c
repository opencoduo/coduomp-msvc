/* Retail engine tr_init translation unit (0x0c12a0..0x0c5590), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define RENDERER_INIT_C_PIECE 1
#include "client/engine/renderer/renderer_init.c"
#undef RENDERER_INIT_C_PIECE
#include "client/engine/renderer/renderer_screenshot.c"
#define RENDERER_INIT_C_PIECE 2
#include "client/engine/renderer/renderer_init.c"
#undef RENDERER_INIT_C_PIECE
#define RENDERER_VBO_C_PIECE 1
#include "client/engine/renderer/renderer_vbo.c"
#undef RENDERER_VBO_C_PIECE
#include "client/engine/renderer/renderer_register.c"
#define RENDERER_STARTUP_C_PIECE 1
#include "client/engine/renderer/renderer_startup.c"
#undef RENDERER_STARTUP_C_PIECE
#define RENDERER_SHADER_LIFECYCLE_C_PIECE 1
#include "client/engine/renderer/renderer_shader_lifecycle.c"
#undef RENDERER_SHADER_LIFECYCLE_C_PIECE
#define RENDERER_STARTUP_C_PIECE 2
#include "client/engine/renderer/renderer_startup.c"
#undef RENDERER_STARTUP_C_PIECE
#include "client/engine/renderer/renderer_api.c"
#include "client/engine/renderer/punkbuster_gl.c"
#define VECTOR_MATH_C_PIECE 3
#include "client/engine/math/vector_math.c"
#undef VECTOR_MATH_C_PIECE
