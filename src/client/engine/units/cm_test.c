/* Retail engine cm_test translation unit (0x0256a0..0x025d50), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define COLLISION_QUERIES_C_PIECE 3
#include "collision/collision_queries.c"
#undef COLLISION_QUERIES_C_PIECE
#include "collision/collision_leaf_queries.c"
#include "collision/collision_point_contents.c"
#define COLLISION_QUERIES_C_PIECE 4
#include "collision/collision_queries.c"
#undef COLLISION_QUERIES_C_PIECE
#include "collision/collision_area.c"
