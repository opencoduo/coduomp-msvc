/* Retail game q_parse translation unit (0x20056a80..0x200578e0). */
#include "qcommon/com_parse.h"

/* Unit-local storage: retail .bss 0x200face8..0x200fb0f7. These
 * declarations give the shared definitions in com_parse.c internal linkage
 * here. The unit-local spellings com_restOfLine and com_tokenPos reproduce
 * retail's name-hashed .bss order (originals unknown). */
#define com_parseRestOfLineBuffer com_restOfLine
#define com_tokenStart com_tokenPos
static int32_t com_numParseSessions;
static char com_parseRestOfLineBuffer[MAX_TOKEN_CHARS];
static char *com_lastTokenStart;
static char *com_tokenStart;

#include "qcommon/com_parse.c"
