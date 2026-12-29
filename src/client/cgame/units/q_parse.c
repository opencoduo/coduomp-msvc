/* Retail cgame q_parse translation unit (0x3004d250..0x3004e0c0). */
#include "qcommon/com_parse.h"

/* Unit-local storage: retail .bss 0x300dca48..0x300dce57, as in game. These declarations give the shared definitions in com_parse.c
 * internal linkage here; com_restOfLine and com_tokenPos are the spellings
 * that reproduce retail's name-hashed .bss order. */
#define com_parseRestOfLineBuffer com_restOfLine
#define com_tokenStart com_tokenPos
static int32_t com_numParseSessions;
static char com_parseRestOfLineBuffer[MAX_TOKEN_CHARS];
static char *com_lastTokenStart;
static char *com_tokenStart;

#include "qcommon/com_parse.c"
