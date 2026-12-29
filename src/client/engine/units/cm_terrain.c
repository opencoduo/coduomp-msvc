/* Retail engine cm_terrain translation unit (0x0239a0..0x0256a0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "collision/collision_triangle_soup.c"
#include "collision/collision_terrain_point.c"
#include "collision/collision_terrain_sphere.c"
#include "collision/collision_terrain_position.c"
#include "collision/collision_terrain_dispatch.c"
