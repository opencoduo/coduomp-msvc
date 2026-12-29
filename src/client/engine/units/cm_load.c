/* Retail engine cm_load translation unit (0x01c3d0..0x01da40), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "collision/collision_map_load.c"
#define COLLISION_QUERIES_C_PIECE 1
#include "collision/collision_queries.c"
#undef COLLISION_QUERIES_C_PIECE
#include "collision/collision_globals.c"
