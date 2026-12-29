/* Retail engine tr_xmodel translation unit (0x11f590..0x1213e0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define RENDERER_DRAW_SURFS_C_PIECE 9
#include "client/engine/renderer/renderer_draw_surfs.c"
#undef RENDERER_DRAW_SURFS_C_PIECE
#define BACKEND_XMODEL_C_PIECE 1
#include "client/engine/renderer/backend_xmodel.c"
#undef BACKEND_XMODEL_C_PIECE
#define RENDERER_DRAW_SURFS_C_PIECE 10
#include "client/engine/renderer/renderer_draw_surfs.c"
#undef RENDERER_DRAW_SURFS_C_PIECE
#define BACKEND_XMODEL_C_PIECE 2
#include "client/engine/renderer/backend_xmodel.c"
#undef BACKEND_XMODEL_C_PIECE
