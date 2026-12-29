/* Retail engine md4 translation unit (0x048c00..0x049580), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define Q_CHECKSUM_C_PIECE 2
#include "qcommon/q_checksum.c"
#undef Q_CHECKSUM_C_PIECE
