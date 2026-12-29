/* Retail engine cl_net_chan translation unit (0x0173f0..0x017ba0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define CLIENT_NETCHAN_C_PIECE 1
#include "client/engine/client/client_netchan.c"
#undef CLIENT_NETCHAN_C_PIECE
#define NET_CHANNEL_C_PIECE 1
#include "client/engine/networking/net_channel.c"
#undef NET_CHANNEL_C_PIECE
#define CLIENT_NETCHAN_C_PIECE 2
#include "client/engine/client/client_netchan.c"
#undef CLIENT_NETCHAN_C_PIECE
