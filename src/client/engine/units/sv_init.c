/* Retail engine sv_init translation unit (0x05ecf0..0x060a60), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "server/engine/server_configstrings.c"
#define SERVER_GAME_BRIDGE_C_PIECE 4
#include "server/engine/server_game_bridge.c"
#undef SERVER_GAME_BRIDGE_C_PIECE
#define SERVER_STARTUP_C_PIECE 1
#include "server/engine/server_startup.c"
#undef SERVER_STARTUP_C_PIECE
#define SERVER_SNAPSHOT_ARCHIVE_C_PIECE 1
#include "server/engine/server_snapshot_archive.c"
#undef SERVER_SNAPSHOT_ARCHIVE_C_PIECE
#define SERVER_STARTUP_C_PIECE 2
#include "server/engine/server_startup.c"
#undef SERVER_STARTUP_C_PIECE
#include "server/engine/server_lifecycle.c"
