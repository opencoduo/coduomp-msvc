/* Retail engine xsurface translation unit (0x09f570..0x09fc40), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "client/engine/renderer/renderer_xmodel_surface_optimize.c"
