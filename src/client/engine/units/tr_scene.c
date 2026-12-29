/* Retail engine tr_scene translation unit (0x0e5c70..0x0e6830), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define RENDERER_SCENE_C_PIECE 1
#include "client/engine/renderer/renderer_scene.c"
#undef RENDERER_SCENE_C_PIECE
#define RENDERER_DRAW_SURFS_C_PIECE 2
#include "client/engine/renderer/renderer_draw_surfs.c"
#undef RENDERER_DRAW_SURFS_C_PIECE
#define RENDERER_SCENE_C_PIECE 2
#include "client/engine/renderer/renderer_scene.c"
#undef RENDERER_SCENE_C_PIECE
#define RENDERER_DRAW_SURFS_C_PIECE 3
#include "client/engine/renderer/renderer_draw_surfs.c"
#undef RENDERER_DRAW_SURFS_C_PIECE
