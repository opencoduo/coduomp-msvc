/* Retail engine cm_trace translation unit (0x025d70..0x02a500), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "collision/collision_transforms.c"
#include "collision/collision_geometry.c"
#include "collision/collision_test_box_in_brush.c"
#define COLLISION_LEAF_TRACES_C_PIECE 1
#include "collision/collision_leaf_traces.c"
#undef COLLISION_LEAF_TRACES_C_PIECE
#define COLLISION_CAPSULE_TRACES_C_PIECE 1
#include "collision/collision_capsule_traces.c"
#undef COLLISION_CAPSULE_TRACES_C_PIECE
#define COLLISION_TREE_TRACES_C_PIECE 1
#include "collision/collision_tree_traces.c"
#undef COLLISION_TREE_TRACES_C_PIECE
#define COLLISION_TRACE_BOUNDS_C_PIECE 1
#include "collision/collision_trace_bounds.c"
#undef COLLISION_TRACE_BOUNDS_C_PIECE
#define COLLISION_PATCH_DISPATCH_C_PIECE 1
#include "collision/collision_patch_dispatch.c"
#undef COLLISION_PATCH_DISPATCH_C_PIECE
#include "collision/collision_trace_through_brush.c"
#define COLLISION_LEAF_TRACES_C_PIECE 2
#include "collision/collision_leaf_traces.c"
#undef COLLISION_LEAF_TRACES_C_PIECE
#define COLLISION_CAPSULE_TRACES_C_PIECE 2
#include "collision/collision_capsule_traces.c"
#undef COLLISION_CAPSULE_TRACES_C_PIECE
#define COLLISION_TREE_TRACES_C_PIECE 2
#include "collision/collision_tree_traces.c"
#undef COLLISION_TREE_TRACES_C_PIECE
#define COLLISION_TRACE_ENTRY_C_PIECE 1
#include "collision/collision_trace_entry.c"
#undef COLLISION_TRACE_ENTRY_C_PIECE
#define COLLISION_BOX_TRACE_C_PIECE 1
#include "collision/collision_box_trace.c"
#undef COLLISION_BOX_TRACE_C_PIECE
#define COLLISION_PATCH_DISPATCH_C_PIECE 2
#include "collision/collision_patch_dispatch.c"
#undef COLLISION_PATCH_DISPATCH_C_PIECE
#include "collision/collision_sight_trace_through_brush.c"
#define COLLISION_LEAF_TRACES_C_PIECE 3
#include "collision/collision_leaf_traces.c"
#undef COLLISION_LEAF_TRACES_C_PIECE
#define COLLISION_CAPSULE_TRACES_C_PIECE 3
#include "collision/collision_capsule_traces.c"
#undef COLLISION_CAPSULE_TRACES_C_PIECE
#define COLLISION_TREE_TRACES_C_PIECE 3
#include "collision/collision_tree_traces.c"
#undef COLLISION_TREE_TRACES_C_PIECE
#define COLLISION_TRACE_ENTRY_C_PIECE 2
#include "collision/collision_trace_entry.c"
#undef COLLISION_TRACE_ENTRY_C_PIECE
#define COLLISION_BOX_TRACE_C_PIECE 2
#include "collision/collision_box_trace.c"
#undef COLLISION_BOX_TRACE_C_PIECE
