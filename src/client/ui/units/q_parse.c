/* Retail ui q_parse translation unit (0x40005260..0x400060d0). */
#include "qcommon/com_parse.h"

/* Unit-local storage: retail .bss 0x40041838..0x40041c47, as in game. These declarations give the shared definitions in com_parse.c
 * internal linkage here; com_restOfLine and com_tokenPos are the spellings
 * that reproduce retail's name-hashed .bss order. */
#define com_parseRestOfLineBuffer com_restOfLine
#define com_tokenStart com_tokenPos
static int32_t com_numParseSessions;
static char com_parseRestOfLineBuffer[MAX_TOKEN_CHARS];
static char *com_lastTokenStart;
static char *com_tokenStart;

#include "qcommon/com_parse.c"
