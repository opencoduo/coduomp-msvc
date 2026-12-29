/* Retail engine cm_polylib translation unit (0x0217a0..0x0230e0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
/* The whole of winding.c. PrintWinding's "(%5.1f, %5.1f, %5.1f)\n" follows FreeWinding's
 * literal in retail's cm_polylib run (0x00595fa0, after the winding messages), so it is this unit's first body. */
#include "collision/winding.c"
