/* Retail engine net_chan translation unit (0x04cfe0..0x04e550), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
/* The unit's first body is its LittleLong static (0x0044cfe0; Netchan_Process, coduo_lnxded
 * 0x08085130). A header static is emitted where it is defined, so the header comes before the first file. */
#include "qcommon/q_endian.h"
#include "qcommon/net_profile.c"
#define NET_CHANNEL_C_PIECE 2
#include "client/engine/networking/net_channel.c"
#undef NET_CHANNEL_C_PIECE
#include "qcommon/netchan.c"
#define NET_COMPARE_C_PIECE 1
#include "qcommon/net_compare.c"
#undef NET_COMPARE_C_PIECE
#define NET_TEXT_C_PIECE 1
#include "qcommon/net_text.c"
#undef NET_TEXT_C_PIECE
#define NET_COMPARE_C_PIECE 2
#include "qcommon/net_compare.c"
#undef NET_COMPARE_C_PIECE
#include "qcommon/net_loopback.c"
#define NET_ADDRESS_C_PIECE 1
#include "client/engine/networking/net_address.c"
#undef NET_ADDRESS_C_PIECE
#include "qcommon/net_oob.c"
#define NET_TEXT_C_PIECE 2
#include "qcommon/net_text.c"
#undef NET_TEXT_C_PIECE
#include "client/engine/networking/net_oob_services.c"
