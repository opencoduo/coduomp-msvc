/* Retail engine sv_ccmds translation unit (0x0573d0..0x058c50), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define SERVER_OPERATOR_CLIENTS_C_PIECE 1
#include "server/engine/server_operator_clients.c"
#undef SERVER_OPERATOR_CLIENTS_C_PIECE
#define SERVER_OPERATOR_MAPS_C_PIECE 1
#include "server/engine/server_operator_maps.c"
#undef SERVER_OPERATOR_MAPS_C_PIECE
#define SERVER_OPERATOR_CLIENTS_C_PIECE 2
#include "server/engine/server_operator_clients.c"
#undef SERVER_OPERATOR_CLIENTS_C_PIECE
#include "server/engine/server_operator_runtime.c"
