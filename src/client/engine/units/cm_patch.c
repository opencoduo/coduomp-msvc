/* Retail engine cm_patch translation unit (0x01da40..0x0217a0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define COLLISION_QUERIES_C_PIECE 2
#include "collision/collision_queries.c"
#undef COLLISION_QUERIES_C_PIECE
#include "collision/collision_patch_build.c"
#include "collision/collision_patch_trace.c"
