/* Retail engine win_net translation unit (0x06c8e0..0x06dff0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define NET_ADDRESS_C_PIECE 2
#include "client/engine/networking/net_address.c"
#undef NET_ADDRESS_C_PIECE
