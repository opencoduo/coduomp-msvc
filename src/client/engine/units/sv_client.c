/* Retail engine sv_client translation unit (0x058c50..0x05c730), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "server/engine/server_authorize.c"
#define SERVER_CLIENT_RELEASE_C_PIECE 1
#include "server/engine/server_client_release.c"
#undef SERVER_CLIENT_RELEASE_C_PIECE
#include "server/engine/server_connect.c"
#define SERVER_CLIENT_RELEASE_C_PIECE 2
#include "server/engine/server_client_release.c"
#undef SERVER_CLIENT_RELEASE_C_PIECE
#define SERVER_CLIENT_MESSAGE_C_PIECE 1
#include "server/engine/server_client_message.c"
#undef SERVER_CLIENT_MESSAGE_C_PIECE
#define SV_OPERATOR_COMMANDS_C_PIECE 1
#include "client/engine/server/sv_operator_commands.c"
#undef SV_OPERATOR_COMMANDS_C_PIECE
#define SERVER_CLIENT_MESSAGE_C_PIECE 2
#include "server/engine/server_client_message.c"
#undef SERVER_CLIENT_MESSAGE_C_PIECE
#include "server/engine/server_client_gamestate.c"
#include "server/engine/server_download.c"
#define SERVER_CLIENT_MESSAGE_C_PIECE 3
#include "server/engine/server_client_message.c"
#undef SERVER_CLIENT_MESSAGE_C_PIECE
#define SERVER_GAME_DATA_C_PIECE 1
#include "server/engine/server_game_data.c"
#undef SERVER_GAME_DATA_C_PIECE
