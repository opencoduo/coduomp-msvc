/* Retail engine l_precomp translation unit (0x042870..0x047100), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define PRECOMPILER_CORE_C_PIECE 1
#include "qcommon/precompiler_core.c"
#undef PRECOMPILER_CORE_C_PIECE
#include "qcommon/precompiler_define.c"
#define PRECOMPILER_DIRECTIVES_C_PIECE 1
#include "qcommon/precompiler_directives.c"
#undef PRECOMPILER_DIRECTIVES_C_PIECE
#include "qcommon/precompiler_evaluate.c"
#define PRECOMPILER_DIRECTIVES_C_PIECE 2
#include "qcommon/precompiler_directives.c"
#undef PRECOMPILER_DIRECTIVES_C_PIECE
#define PRECOMPILER_CORE_C_PIECE 2
#include "qcommon/precompiler_core.c"
#undef PRECOMPILER_CORE_C_PIECE
#include "qcommon/precompiler_source.c"
