/* Retail engine msg translation unit (0x049580..0x04cfe0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
/* The field tables (msg_delta.c piece 1) come first; see there. */
#define MSG_DELTA_C_PIECE 1
#include "qcommon/msg_delta.c"
#undef MSG_DELTA_C_PIECE
#include "qcommon/msg_base.c"
#define MSG_DELTA_C_PIECE 2
#include "qcommon/msg_delta.c"
#undef MSG_DELTA_C_PIECE
#include "qcommon/msg_huffman.c"
