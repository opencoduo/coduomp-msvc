/* Retail engine xanim translation unit (0x095a30..0x09cce0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects.
 * compiled as C++ (/TP, units.mk) like retail: the unit's uninitialized globals referenced
 * from other units (0x00b8d348, 0x00b6ad08, 0x00b8cd28) are .bss definitions, not COMMON; the Mac build
 * names the file xanim.cpp (__sinit_/xanim_cpp). */
#include "scripting/script_cpp_compat.h"
#define Q_UNIT_PIECES
/* The unit starts at 0x095a30 with its LittleShort static (qcommon/q_endian.h; XAnimLoadFile's
 * four version/count reads, coduo_lnxded xanim static 0x080c182e), then the pool accessors. A header static is
 * emitted where it is defined, so the header comes before the first file, as retail's unit includes it first. */
#include "qcommon/q_endian.h"
#define XANIM_POOL_ACCESSORS_C_PIECE 1
#include "animation/xanim_pool_accessors.c"
#undef XANIM_POOL_ACCESSORS_C_PIECE
#include "animation/xanim_pool_lifecycle.c"
#define XANIM_ASSET_LOAD_C_PIECE 1
#include "animation/xanim_asset_load.c"
#undef XANIM_ASSET_LOAD_C_PIECE
#define XANIM_TREE_C_PIECE 2
#include "animation/xanim_tree.c"
#undef XANIM_TREE_C_PIECE
#define XANIM_TREE_QUERIES_C_PIECE 1
#include "animation/xanim_tree_queries.c"
#undef XANIM_TREE_QUERIES_C_PIECE
#define XANIM_ASSET_LOAD_C_PIECE 2
#include "animation/xanim_asset_load.c"
#undef XANIM_ASSET_LOAD_C_PIECE
#include "animation/xanim_keys.c"
#define XANIM_EVAL_C_PIECE 1
#include "animation/xanim_eval.c"
#undef XANIM_EVAL_C_PIECE
#include "animation/xanim_eval_output.c"
#define XANIM_EVAL_C_PIECE 2
#include "animation/xanim_eval.c"
#undef XANIM_EVAL_C_PIECE
#define XANIM_POOL_NODES_C_PIECE 1
#include "animation/xanim_pool_nodes.c"
#undef XANIM_POOL_NODES_C_PIECE
#define XANIM_RUNTIME_C_PIECE 1
#include "animation/xanim_runtime.c"
#undef XANIM_RUNTIME_C_PIECE
#include "animation/xanim_notetrack.c"
#include "animation/xanim_notify_timing.c"
#define XANIM_RUNTIME_C_PIECE 2
#include "animation/xanim_runtime.c"
#undef XANIM_RUNTIME_C_PIECE
#define XANIM_STATE_C_PIECE 1
#include "animation/xanim_state.c"
#undef XANIM_STATE_C_PIECE
#define XANIM_RUNTIME_C_PIECE 3
#include "animation/xanim_runtime.c"
#undef XANIM_RUNTIME_C_PIECE
#define XANIM_POOL_NODES_C_PIECE 2
#include "animation/xanim_pool_nodes.c"
#undef XANIM_POOL_NODES_C_PIECE
#define XANIM_RUNTIME_C_PIECE 4
#include "animation/xanim_runtime.c"
#undef XANIM_RUNTIME_C_PIECE
#define XANIM_EVAL_C_PIECE 3
#include "animation/xanim_eval.c"
#undef XANIM_EVAL_C_PIECE
#define ANIMATION_DIAGNOSTICS_C_PIECE 2
#include "animation/animation_diagnostics.c"
#undef ANIMATION_DIAGNOSTICS_C_PIECE
#define XANIM_EVAL_C_PIECE 4
#include "animation/xanim_eval.c"
#undef XANIM_EVAL_C_PIECE
#define XANIM_TREE_QUERIES_C_PIECE 2
#include "animation/xanim_tree_queries.c"
#undef XANIM_TREE_QUERIES_C_PIECE
#define XANIM_STATE_C_PIECE 2
#include "animation/xanim_state.c"
#undef XANIM_STATE_C_PIECE
#define XANIM_TREE_QUERIES_C_PIECE 3
#include "animation/xanim_tree_queries.c"
#undef XANIM_TREE_QUERIES_C_PIECE
#define XANIM_STATE_C_PIECE 3
#include "animation/xanim_state.c"
#undef XANIM_STATE_C_PIECE
#define XANIM_RUNTIME_C_PIECE 6
#include "animation/xanim_runtime.c"
#undef XANIM_RUNTIME_C_PIECE
#define XANIM_EVAL_C_PIECE 5
#include "animation/xanim_eval.c"
#undef XANIM_EVAL_C_PIECE
#define ANIMATION_DIAGNOSTICS_C_PIECE 3
#include "animation/animation_diagnostics.c"
#undef ANIMATION_DIAGNOSTICS_C_PIECE
#define XANIM_EVAL_C_PIECE 6
#include "animation/xanim_eval.c"
#undef XANIM_EVAL_C_PIECE
#define XANIM_POOL_NODES_C_PIECE 3
#include "animation/xanim_pool_nodes.c"
#undef XANIM_POOL_NODES_C_PIECE
#define XANIM_STATE_C_PIECE 4
#include "animation/xanim_state.c"
#undef XANIM_STATE_C_PIECE
#define XANIM_RUNTIME_C_PIECE 7
#include "animation/xanim_runtime.c"
#undef XANIM_RUNTIME_C_PIECE
#include "animation/xanim_tree_clear.c"
#define XANIM_STATE_C_PIECE 5
#include "animation/xanim_state.c"
#undef XANIM_STATE_C_PIECE
#define XANIM_RUNTIME_C_PIECE 8
#include "animation/xanim_runtime.c"
#undef XANIM_RUNTIME_C_PIECE
#define XANIM_STATE_C_PIECE 6
#include "animation/xanim_state.c"
#undef XANIM_STATE_C_PIECE
#define XANIM_TREE_C_PIECE 3
#include "animation/xanim_tree.c"
#undef XANIM_TREE_C_PIECE
#define XANIM_TREE_QUERIES_C_PIECE 4
#include "animation/xanim_tree_queries.c"
#undef XANIM_TREE_QUERIES_C_PIECE
#define XANIM_STATE_C_PIECE 7
#include "animation/xanim_state.c"
#undef XANIM_STATE_C_PIECE
#define XANIM_POOL_ACCESSORS_C_PIECE 2
#include "animation/xanim_pool_accessors.c"
#undef XANIM_POOL_ACCESSORS_C_PIECE
#define XANIM_RUNTIME_C_PIECE 9
#include "animation/xanim_runtime.c"
#undef XANIM_RUNTIME_C_PIECE
#define XANIM_TREE_QUERIES_C_PIECE 5
#include "animation/xanim_tree_queries.c"
#undef XANIM_TREE_QUERIES_C_PIECE
#define XANIM_RUNTIME_C_PIECE 10
#include "animation/xanim_runtime.c"
#undef XANIM_RUNTIME_C_PIECE
#include "animation/xanim_serialization.c"
#include "client/engine/animation/xanim_globals.c"
