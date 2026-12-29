/* Retail engine sv_snapshot translation unit (0x064000..0x066f50), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define SERVER_SNAPSHOT_SEND_C_PIECE 1
#include "server/engine/server_snapshot_send.c"
#undef SERVER_SNAPSHOT_SEND_C_PIECE
#define SERVER_COMMANDS_C_PIECE 2
#include "server/engine/server_commands.c"
#undef SERVER_COMMANDS_C_PIECE
#define SERVER_SNAPSHOT_ARCHIVE_C_PIECE 2
#include "server/engine/server_snapshot_archive.c"
#undef SERVER_SNAPSHOT_ARCHIVE_C_PIECE
#define SERVER_SNAPSHOT_SEND_C_PIECE 2
#include "server/engine/server_snapshot_send.c"
#undef SERVER_SNAPSHOT_SEND_C_PIECE
#define SERVER_SNAPSHOT_ARCHIVE_C_PIECE 3
#include "server/engine/server_snapshot_archive.c"
#undef SERVER_SNAPSHOT_ARCHIVE_C_PIECE
#define SERVER_SNAPSHOT_SEND_C_PIECE 3
#include "server/engine/server_snapshot_send.c"
#undef SERVER_SNAPSHOT_SEND_C_PIECE
