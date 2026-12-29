/* Retail engine scr_memorytree translation unit (0x080650..0x081080), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects.
 * compiled as C++ (/TP, units.mk) like retail; the compatibility header comes first. */
#include "scripting/script_cpp_compat.h"
#define Q_UNIT_PIECES
#include "scripting/script_memory.c"
