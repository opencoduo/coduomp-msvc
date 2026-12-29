/* Retail engine tr_main translation unit (0x0e2dd0..0x0e5c70), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define RENDERER_FOG_C_PIECE 1
#include "client/engine/renderer/renderer_fog.c"
#undef RENDERER_FOG_C_PIECE
#include "client/engine/renderer/renderer_timing.c"
#include "client/engine/renderer/renderer_cull.c"
#include "client/engine/renderer/renderer_transform.c"
#define RENDERER_ORIENTATION_C_PIECE 1
#include "client/engine/renderer/renderer_orientation.c"
#undef RENDERER_ORIENTATION_C_PIECE
#define RENDERER_FOG_C_PIECE 2
#include "client/engine/renderer/renderer_fog.c"
#undef RENDERER_FOG_C_PIECE
#define RENDERER_ORIENTATION_C_PIECE 2
#include "client/engine/renderer/renderer_orientation.c"
#undef RENDERER_ORIENTATION_C_PIECE
#define RENDERER_DRAW_SURFS_C_PIECE 1
#include "client/engine/renderer/renderer_draw_surfs.c"
#undef RENDERER_DRAW_SURFS_C_PIECE
