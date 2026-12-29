/* Retail engine com_memory translation unit (0x0350f0..0x036430), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "qcommon/hunk_types.h"
/* Retail .bss region 1 (per-unit data): the hunk state is this unit's statics;
 * other units reach them only through the Hunk_* functions (Mac likewise calls
 * Hunk_MemoryRemaining/Hunk_ReallocateTempMemory). Quake 3 common.c's hunk statics in its
 * definition order; the region-1 name hash and first-mention ties give retail's order: s_hunkTotal 0x0096786c, s_zoneTotal 0x00967870, hunk_high 0x00967874, hunkblocks
 * 0x00967884, logfile 0x00967888, hunk_low 0x0096788c. The total size is its own object: LTCG
 * keeps it apart from the cursors (linked_list_end 0x004820fa reloads highTemp before the total
 * after Com_Error). logfile is the hunk log's own handle in this unit. */
static hunk_log_block_t *hunkblocks;
static hunkUsed_t hunk_low, hunk_high;
static int s_hunkTotal;
static int s_zoneTotal;
static int32_t logfile;
#include "qcommon/q_filter.c"
#define Q_CHECKSUM_C_PIECE 1
#include "qcommon/q_checksum.c"
#undef Q_CHECKSUM_C_PIECE
#include "qcommon/com_time.c"
#define Q_MEMORY_C_PIECE 1
#include "qcommon/q_memory.c"
#undef Q_MEMORY_C_PIECE
#define HUNK_DIAGNOSTICS_C_PIECE 1
#include "qcommon/hunk_diagnostics.c"
#undef HUNK_DIAGNOSTICS_C_PIECE
#include "qcommon/hunk_touch.c"
#define HUNK_ALLOC_C_PIECE 1
#include "qcommon/hunk_alloc.c"
#undef HUNK_ALLOC_C_PIECE
#define HUNK_DIAGNOSTICS_C_PIECE 2
#include "qcommon/hunk_diagnostics.c"
#undef HUNK_DIAGNOSTICS_C_PIECE
#include "qcommon/hunk_state.c"
#define HUNK_ALLOC_C_PIECE 2
#include "qcommon/hunk_alloc.c"
#undef HUNK_ALLOC_C_PIECE
#define Q_MEMORY_C_PIECE 2
#include "qcommon/q_memory.c"
#undef Q_MEMORY_C_PIECE
#include "client/engine/memory/hunk.c"
