/* Retail engine sv_main translation unit (0x060a60..0x063640), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define SERVER_COMMANDS_C_PIECE 1
#include "server/engine/server_commands.c"
#undef SERVER_COMMANDS_C_PIECE
#include "server/engine/server_master.c"
#define SERVER_PACKET_C_PIECE 1
#include "server/engine/server_packet.c"
#undef SERVER_PACKET_C_PIECE
#include "server/engine/server_punkbuster_queries.c"
#define SERVER_PACKET_C_PIECE 2
#include "server/engine/server_packet.c"
#undef SERVER_PACKET_C_PIECE
#define SERVER_CLIENT_MAINTENANCE_C_PIECE 1
#include "server/engine/server_client_maintenance.c"
#undef SERVER_CLIENT_MAINTENANCE_C_PIECE
#define SERVER_CLIENT_RELEASE_C_PIECE 3
#include "server/engine/server_client_release.c"
#undef SERVER_CLIENT_RELEASE_C_PIECE
#define SERVER_CLIENT_MAINTENANCE_C_PIECE 2
#include "server/engine/server_client_maintenance.c"
#undef SERVER_CLIENT_MAINTENANCE_C_PIECE
#include "server/engine/server_frame.c"
