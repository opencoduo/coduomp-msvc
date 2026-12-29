/* Retail engine win_cpu translation unit (0x068f50..0x0699b0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define SYSTEM_CPU_C_PIECE 1
#include "client/engine/system_cpu.c"
#undef SYSTEM_CPU_C_PIECE
#include "client/engine/system_video_memory.c"
#define SYSTEM_CPU_C_PIECE 2
#include "client/engine/system_cpu.c"
#undef SYSTEM_CPU_C_PIECE
