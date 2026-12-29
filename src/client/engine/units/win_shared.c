/* Retail engine win_shared translation unit (0x06dff0..0x06e2e0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "client/engine/system_time.c"
#define SYSTEM_CPU_C_PIECE 4
#include "client/engine/system_cpu.c"
#undef SYSTEM_CPU_C_PIECE
#define SYSTEM_PLATFORM_C_PIECE 5
#include "client/engine/system_platform.c"
#undef SYSTEM_PLATFORM_C_PIECE
