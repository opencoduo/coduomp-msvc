/* Retail engine scr_yacc translation unit (0x090f30..0x093840), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects.
 * the Bison parser (script_yy_parse.c: __yy_memcpy, yyparse, yyerror) is part of this LTCG
 * unit at its retail positions; its node constructors take by-value sval_u words and stay cdecl. */
#define Q_UNIT_PIECES
#define SCRIPT_YY_PARSE_C_PIECE 1
#include "scripting/generated/windows/script_yy_parse.c"
#undef SCRIPT_YY_PARSE_C_PIECE
#include "scripting/script_yy_tokens.c"
#define SCRIPT_YY_RUNTIME_C_PIECE 1
#include "scripting/script_yy_runtime.c"
#undef SCRIPT_YY_RUNTIME_C_PIECE
#define SCRIPT_YY_PARSE_C_PIECE 2
#include "scripting/generated/windows/script_yy_parse.c"
#undef SCRIPT_YY_PARSE_C_PIECE
#define SCRIPT_COMPILE_LOAD_C_PIECE 4
#include "scripting/script_compile_load.c"
#undef SCRIPT_COMPILE_LOAD_C_PIECE
#define SCRIPT_YY_RUNTIME_C_PIECE 2
#include "scripting/script_yy_runtime.c"
#undef SCRIPT_YY_RUNTIME_C_PIECE
#include "scripting/generated/windows/script_yy_tables.c"
