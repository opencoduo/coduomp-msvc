/* Retail engine cm_staticmodels translation unit (0x0230e0..0x0239a0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "collision/collision_static_models.c"
#define COLLISION_STATIC_MODEL_TRACE_C_PIECE 1
#include "collision/collision_static_model_trace.c"
#undef COLLISION_STATIC_MODEL_TRACE_C_PIECE
