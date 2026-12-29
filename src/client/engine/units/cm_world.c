/* Retail engine cm_world translation unit (0x02a500..0x02bbc0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define COLLISION_WORLD_SECTOR_C_PIECE 1
#include "collision/collision_world_sector.c"
#undef COLLISION_WORLD_SECTOR_C_PIECE
#define COLLISION_TRACE_BOUNDS_C_PIECE 2
#include "collision/collision_trace_bounds.c"
#undef COLLISION_TRACE_BOUNDS_C_PIECE
#define COLLISION_STATIC_MODEL_TRACE_C_PIECE 2
#include "collision/collision_static_model_trace.c"
#undef COLLISION_STATIC_MODEL_TRACE_C_PIECE
#include "collision/collision_entity_traversal.c"
#define COLLISION_STATIC_MODEL_TRACE_C_PIECE 3
#include "collision/collision_static_model_trace.c"
#undef COLLISION_STATIC_MODEL_TRACE_C_PIECE
#define COLLISION_QUERIES_C_PIECE 5
#include "collision/collision_queries.c"
#undef COLLISION_QUERIES_C_PIECE
