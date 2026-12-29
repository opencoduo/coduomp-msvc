/* Retail engine win_main translation unit (0x06a960..0x06c8e0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "client/engine/system_info.c"
#define SYSTEM_CPU_C_PIECE 3
#include "client/engine/system_cpu.c"
#undef SYSTEM_CPU_C_PIECE
#define SYSTEM_PLATFORM_C_PIECE 2
#include "client/engine/system_platform.c"
#undef SYSTEM_PLATFORM_C_PIECE
#include "client/engine/system_fatal.c"
#define SYSTEM_PLATFORM_C_PIECE 3
#include "client/engine/system_platform.c"
#undef SYSTEM_PLATFORM_C_PIECE
#include "client/engine/system_event.c"
#define SYSTEM_INPUT_C_PIECE 2
#include "client/engine/system_input.c"
#undef SYSTEM_INPUT_C_PIECE
#define SYSTEM_PLATFORM_C_PIECE 4
#include "client/engine/system_platform.c"
#undef SYSTEM_PLATFORM_C_PIECE
#include "client/engine/system_process_lock.c"
#include "client/engine/system_main.c"
