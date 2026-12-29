/* Retail engine scr_parsetree translation unit (0x081c60..0x082270), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "scripting/generated/windows/script_yy_ast_builders.c"
#include "scripting/generated/windows/script_parse_nodes.c"
