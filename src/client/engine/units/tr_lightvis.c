/* Retail engine tr_lightvis translation unit (0x0c5590..0x0c8820), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define RENDERER_STARTUP_C_PIECE 3
#include "client/engine/renderer/renderer_startup.c"
#undef RENDERER_STARTUP_C_PIECE
#define RENDERER_LIGHT_VISIBILITY_C_PIECE 1
#include "client/engine/renderer/renderer_light_visibility.c"
#undef RENDERER_LIGHT_VISIBILITY_C_PIECE
#define COLLISION_WORLD_SECTOR_C_PIECE 2
#include "collision/collision_world_sector.c"
#undef COLLISION_WORLD_SECTOR_C_PIECE
#define RENDERER_LIGHT_VISIBILITY_C_PIECE 2
#include "client/engine/renderer/renderer_light_visibility.c"
#undef RENDERER_LIGHT_VISIBILITY_C_PIECE
#define RENDERER_DLIGHTS_C_PIECE 1
#include "client/engine/renderer/renderer_dlights.c"
#undef RENDERER_DLIGHTS_C_PIECE
#define RENDERER_LIGHT_VISIBILITY_C_PIECE 3
#include "client/engine/renderer/renderer_light_visibility.c"
#undef RENDERER_LIGHT_VISIBILITY_C_PIECE
#include "client/engine/renderer/renderer_entity_lighting.c"
#define RENDERER_LIGHT_VISIBILITY_C_PIECE 4
#include "client/engine/renderer/renderer_light_visibility.c"
#undef RENDERER_LIGHT_VISIBILITY_C_PIECE
