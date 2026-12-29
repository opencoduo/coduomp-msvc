/* Retail engine l_script translation unit (0x047100..0x048c00), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "qcommon/precompiler_tokenizer.c"
#include "qcommon/precompiler_script.c"
