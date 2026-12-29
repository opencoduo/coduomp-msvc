/* Retail engine tr_world translation unit (0x11ca30..0x11d000), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define RENDERER_DLIGHTS_C_PIECE 3
#include "client/engine/renderer/renderer_dlights.c"
#undef RENDERER_DLIGHTS_C_PIECE
#define RENDERER_DRAW_SURFS_C_PIECE 7
#include "client/engine/renderer/renderer_draw_surfs.c"
#undef RENDERER_DRAW_SURFS_C_PIECE
#include "client/engine/renderer/renderer_world.c"
#define RENDERER_DRAW_SURFS_C_PIECE 8
#include "client/engine/renderer/renderer_draw_surfs.c"
#undef RENDERER_DRAW_SURFS_C_PIECE
