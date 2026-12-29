/* Retail engine tr_backend translation unit (0x0bd990..0x0c12a0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "client/engine/renderer/gl_state.c"
#include "client/engine/renderer/gl_draw.c"
#include "client/engine/renderer/backend_view.c"
#include "client/engine/renderer/backend_lighting.c"
#include "client/engine/renderer/backend_draw_surfs.c"
#define BACKEND_2D_C_PIECE 1
#include "client/engine/renderer/backend_2d.c"
#undef BACKEND_2D_C_PIECE
#include "client/engine/renderer/cinematic.c"
#define BACKEND_2D_C_PIECE 2
#include "client/engine/renderer/backend_2d.c"
#undef BACKEND_2D_C_PIECE
#include "client/engine/renderer/backend_commands.c"
