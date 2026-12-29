/* Retail engine tr_surface translation unit (0x0f0c40..0x0f3c30), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define BACKEND_GEOMETRY_C_PIECE 2
#include "client/engine/renderer/backend_geometry.c"
#undef BACKEND_GEOMETRY_C_PIECE
#define BACKEND_ENTITY_SURFACES_C_PIECE 1
#include "client/engine/renderer/backend_entity_surfaces.c"
#undef BACKEND_ENTITY_SURFACES_C_PIECE
#define BACKEND_GEOMETRY_C_PIECE 3
#include "client/engine/renderer/backend_geometry.c"
#undef BACKEND_GEOMETRY_C_PIECE
#define BACKEND_ENTITY_SURFACES_C_PIECE 2
#include "client/engine/renderer/backend_entity_surfaces.c"
#undef BACKEND_ENTITY_SURFACES_C_PIECE
