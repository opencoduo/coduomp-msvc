/* Retail engine tr_bsp translation unit (0x10aaa0..0x10e780), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define RENDERER_IMAGE_C_PIECE 5
#include "client/engine/renderer/renderer_image.c"
#undef RENDERER_IMAGE_C_PIECE
#define RENDERER_LIGHTMAP_C_PIECE 1
#include "client/engine/renderer/renderer_lightmap.c"
#undef RENDERER_LIGHTMAP_C_PIECE
#define RENDERER_IMAGE_C_PIECE 6
#include "client/engine/renderer/renderer_image.c"
#undef RENDERER_IMAGE_C_PIECE
#define RENDERER_LIGHTMAP_C_PIECE 2
#include "client/engine/renderer/renderer_lightmap.c"
#undef RENDERER_LIGHTMAP_C_PIECE
#include "client/engine/renderer/renderer_world_optimize.c"
#include "client/engine/renderer/renderer_world_load.c"
