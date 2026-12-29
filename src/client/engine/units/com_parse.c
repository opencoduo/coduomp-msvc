/* Retail engine com_parse translation unit (0x04e550..0x04f2d0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "qcommon/com_parse.h"

/* Unit-local storage, as the game q_parse unit: retail region-1 .bss 0x009b8020..0x009b842f in
 * name-hashed order (com_numParseSessions, com_restOfLine, com_lastTokenStart, com_tokenPos); the same
 * unit-local spellings give the game's order. These declarations give the shared definitions in
 * com_parse.c internal linkage here. */
#define com_parseRestOfLineBuffer com_restOfLine
#define com_tokenStart com_tokenPos
static int32_t com_numParseSessions;
static char com_parseRestOfLineBuffer[MAX_TOKEN_CHARS];
static char *com_lastTokenStart;
static char *com_tokenStart;

#include "qcommon/com_parse.c"
