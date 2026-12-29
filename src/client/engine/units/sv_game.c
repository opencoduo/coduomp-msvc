/* Retail engine sv_game translation unit (0x05c730..0x05ecf0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define SERVER_GAME_DATA_C_PIECE 2
#include "server/engine/server_game_data.c"
#undef SERVER_GAME_DATA_C_PIECE
#define SERVER_GAME_BRIDGE_C_PIECE 1
#include "server/engine/server_game_bridge.c"
#undef SERVER_GAME_BRIDGE_C_PIECE
#define COLLISION_SERVER_ENTITY_C_PIECE 1
#include "collision/collision_server_entity.c"
#undef COLLISION_SERVER_ENTITY_C_PIECE
#include "server/engine/server_game_queries.c"
#define COLLISION_SERVER_ENTITY_C_PIECE 2
#include "collision/collision_server_entity.c"
#undef COLLISION_SERVER_ENTITY_C_PIECE
#define SERVER_GAME_BRIDGE_C_PIECE 2
#include "server/engine/server_game_bridge.c"
#undef SERVER_GAME_BRIDGE_C_PIECE
#include "server/engine/server_game_hunk.c"
#define SERVER_GAME_DATA_C_PIECE 3
#include "server/engine/server_game_data.c"
#undef SERVER_GAME_DATA_C_PIECE
#define SERVER_GAME_BRIDGE_C_PIECE 3
#include "server/engine/server_game_bridge.c"
#undef SERVER_GAME_BRIDGE_C_PIECE
#define SERVER_GAME_SYSCALLS_C_PIECE 1
#include "server/engine/server_game_syscalls.c"
#undef SERVER_GAME_SYSCALLS_C_PIECE
#include "server/engine/server_xmodel.c"
#include "server/engine/server_dobj.c"
#include "math/local_matrix_transform_vector43.c"
#define SV_OPERATOR_COMMANDS_C_PIECE 2
#include "client/engine/server/sv_operator_commands.c"
#undef SV_OPERATOR_COMMANDS_C_PIECE
#define SERVER_OPERATOR_MAPS_C_PIECE 2
#include "server/engine/server_operator_maps.c"
#undef SERVER_OPERATOR_MAPS_C_PIECE
#define SERVER_GAME_LIFECYCLE_C_PIECE 1
#include "server/engine/server_game_lifecycle.c"
#undef SERVER_GAME_LIFECYCLE_C_PIECE
#define SERVER_GAME_SYSCALLS_C_PIECE 2
#include "server/engine/server_game_syscalls.c"
#undef SERVER_GAME_SYSCALLS_C_PIECE
#define SERVER_GAME_LIFECYCLE_C_PIECE 2
#include "server/engine/server_game_lifecycle.c"
#undef SERVER_GAME_LIFECYCLE_C_PIECE
#include "client/engine/server/sv_game_syscalls.c"
