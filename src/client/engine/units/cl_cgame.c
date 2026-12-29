/* Retail engine cl_cgame translation unit (0x001180..0x005d00), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define CGAME_SYSCALLS_C_PIECE 1
#include "client/engine/client/cgame_syscalls.c"
#undef CGAME_SYSCALLS_C_PIECE
#define SERVER_COMMANDS_C_PIECE 1
#include "client/engine/client/server_commands.c"
#undef SERVER_COMMANDS_C_PIECE
#include "client/engine/client/snapshots.c"
#define CGAME_SYSCALLS_C_PIECE 2
#include "client/engine/client/cgame_syscalls.c"
#undef CGAME_SYSCALLS_C_PIECE
#define SERVER_COMMANDS_C_PIECE 2
#include "client/engine/client/server_commands.c"
#undef SERVER_COMMANDS_C_PIECE
#define CGAME_INIT_C_PIECE 1
#include "client/engine/client/cgame_init.c"
#undef CGAME_INIT_C_PIECE
#include "client/engine/client/dobj_client.c"
#define SURFACE_TYPES_C_PIECE 1
#include "client/engine/surface_types.c"
#undef SURFACE_TYPES_C_PIECE
#define CGAME_SYSCALLS_C_PIECE 3
#include "client/engine/client/cgame_syscalls.c"
#undef CGAME_SYSCALLS_C_PIECE
#define CGAME_INIT_C_PIECE 2
#include "client/engine/client/cgame_init.c"
#undef CGAME_INIT_C_PIECE
#define CGAME_SYSCALLS_C_PIECE 4
#include "client/engine/client/cgame_syscalls.c"
#undef CGAME_SYSCALLS_C_PIECE
#define CGAME_INIT_C_PIECE 3
#include "client/engine/client/cgame_init.c"
#undef CGAME_INIT_C_PIECE
#define CGAME_FRAME_C_PIECE 1
#include "client/engine/client/cgame_frame.c"
#undef CGAME_FRAME_C_PIECE
