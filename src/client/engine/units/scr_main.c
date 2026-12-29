/* Retail engine scr_main translation unit (0x07f950..0x080650), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects.
 * compiled as C++ (/TP, units.mk) like retail: its uninitialized globals referenced from
 * other units (0x009d65f4 by EmitCall, 0x009d67a4..0x009d67c4) are .bss definitions, not COMMON; the Mac
 * build mangles the file's statics (SL_FindCanonicalString__FPCc, Scr_IsIdentifier__FPCc). */
#include "scripting/script_cpp_compat.h"
#define Q_UNIT_PIECES
#include "scripting/script_runtime_callbacks.c"
#define SCRIPT_SOURCE_POSITIONS_C_PIECE 1
#include "scripting/script_source_positions.c"
#undef SCRIPT_SOURCE_POSITIONS_C_PIECE
#define SCRIPT_COMPILE_LOAD_C_PIECE 2
#include "scripting/script_compile_load.c"
#undef SCRIPT_COMPILE_LOAD_C_PIECE
#define SCRIPT_STRING_C_PIECE 1
#include "scripting/script_string.c"
#undef SCRIPT_STRING_C_PIECE
#define SCRIPT_COMPILE_LOAD_C_PIECE 3
#include "scripting/script_compile_load.c"
#undef SCRIPT_COMPILE_LOAD_C_PIECE
#include "client/engine/scripting/script_global_storage.c"
