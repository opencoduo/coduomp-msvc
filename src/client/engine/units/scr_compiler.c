/* Retail engine scr_compiler translation unit (0x079ac0..0x07f950), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects.
 * compiled as C++ (/TP, units.mk) like retail: IsUndefinedExpression 0x0047d230 returns a
 * C++ bool (cmp [eax],0x1b; sete al, no zero-extension) beside the int IsUndefinedPrimitiveExpression
 * 0x0047d220 (xor eax,eax; sete al); globals referenced from other units (0x009d65d4 by
 * Scr_CheckAnimsDefined) are .bss definitions, not COMMON; the Mac build mangles the file's statics
 * (EmitStatement__F6sval_u). */
#include "scripting/script_cpp_compat.h"
#define Q_UNIT_PIECES
#define SCRIPT_CODE_EMIT_C_PIECE 1
#include "scripting/script_code_emit.c"
#undef SCRIPT_CODE_EMIT_C_PIECE
#define SCRIPT_COMPILE_EXPR_C_PIECE 1
#include "scripting/script_compile_expr.c"
#undef SCRIPT_COMPILE_EXPR_C_PIECE
#define SCRIPT_CODE_EMIT_C_PIECE 2
#include "scripting/script_code_emit.c"
#undef SCRIPT_CODE_EMIT_C_PIECE
#define SCRIPT_COMPILE_EXPR_C_PIECE 2
#include "scripting/script_compile_expr.c"
#undef SCRIPT_COMPILE_EXPR_C_PIECE
#include "scripting/script_compile_statements.c"
#include "scripting/script_compile_developer.c"
#define SCRIPT_COMPILE_LOAD_C_PIECE 1
#include "scripting/script_compile_load.c"
#undef SCRIPT_COMPILE_LOAD_C_PIECE
