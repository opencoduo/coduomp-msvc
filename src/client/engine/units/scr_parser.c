/* Retail engine scr_parser translation unit (0x081080..0x081c60), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects.
 * compiled as C++ (/TP, units.mk) like retail; the Mac build mangles the file's statics
 * (RuntimeErrorInternal__F16print_msg_type_tPCcUiPCcPCc, PrintSourcePos__F..., GetPrevSourcePos__FPCcUi). */
#include "scripting/script_cpp_compat.h"
#define Q_UNIT_PIECES
#define SCRIPT_SOURCE_POSITIONS_C_PIECE 2
#include "scripting/script_source_positions.c"
#undef SCRIPT_SOURCE_POSITIONS_C_PIECE
#include "scripting/script_error_reporting.c"
