/* Retail engine tr_image translation unit (0x104730..0x10aaa0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define RENDERER_TEXTURE_REMAP_C_PIECE 2
#include "client/engine/renderer/renderer_texture_remap.c"
#undef RENDERER_TEXTURE_REMAP_C_PIECE
#define RENDERER_IMAGE_C_PIECE 1
#include "client/engine/renderer/renderer_image.c"
#undef RENDERER_IMAGE_C_PIECE
#define RENDERER_MODEL_LOAD_C_PIECE 1
#include "client/engine/renderer/renderer_model_load.c"
#undef RENDERER_MODEL_LOAD_C_PIECE
#define RENDERER_IMAGE_C_PIECE 2
#include "client/engine/renderer/renderer_image.c"
#undef RENDERER_IMAGE_C_PIECE
#include "client/engine/renderer/renderer_color_mappings.c"
#define RENDERER_IMAGE_C_PIECE 3
#include "client/engine/renderer/renderer_image.c"
#undef RENDERER_IMAGE_C_PIECE
#define RENDERER_MODEL_REGISTER_C_PIECE 1
#include "client/engine/renderer/renderer_model_register.c"
#undef RENDERER_MODEL_REGISTER_C_PIECE
#define RENDERER_IMAGE_C_PIECE 4
#include "client/engine/renderer/renderer_image.c"
#undef RENDERER_IMAGE_C_PIECE
