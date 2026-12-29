/* Retail engine sv_net_chan translation unit (0x063640..0x064000), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define SERVER_NETCHAN_C_PIECE 1
#include "server/engine/server_netchan.c"
#undef SERVER_NETCHAN_C_PIECE
#include "client/engine/server/sv_netchan.c"
#define SERVER_NETCHAN_C_PIECE 2
#include "server/engine/server_netchan.c"
#undef SERVER_NETCHAN_C_PIECE
