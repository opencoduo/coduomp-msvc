/* Retail engine tr_dpvs translation unit (0x10eae0..0x112ab0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define RENDERER_DPVS_C_PIECE 1
#include "client/engine/renderer/renderer_dpvs.c"
#undef RENDERER_DPVS_C_PIECE
#define RENDERER_ORIENTATION_C_PIECE 3
#include "client/engine/renderer/renderer_orientation.c"
#undef RENDERER_ORIENTATION_C_PIECE
#define RENDERER_DPVS_C_PIECE 2
#include "client/engine/renderer/renderer_dpvs.c"
#undef RENDERER_DPVS_C_PIECE
#define RENDERER_DLIGHTS_C_PIECE 2
#include "client/engine/renderer/renderer_dlights.c"
#undef RENDERER_DLIGHTS_C_PIECE
#define RENDERER_DRAW_SURFS_C_PIECE 5
#include "client/engine/renderer/renderer_draw_surfs.c"
#undef RENDERER_DRAW_SURFS_C_PIECE
#define RENDERER_DPVS_C_PIECE 3
#include "client/engine/renderer/renderer_dpvs.c"
#undef RENDERER_DPVS_C_PIECE
