/* Retail engine scr_stringlist translation unit (0x082270..0x082ed0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects.
 * compiled as C++ (/TP, units.mk) like retail; the Mac build names the file
 * scr_stringlist.cpp (__sinit_/scr_stringlist_cpp) and mangles its statics (GetHashCode__FPCcUi). */
#include "scripting/script_cpp_compat.h"
#define Q_UNIT_PIECES
#define SCRIPT_STRING_C_PIECE 2
#include "scripting/script_string.c"
#undef SCRIPT_STRING_C_PIECE
