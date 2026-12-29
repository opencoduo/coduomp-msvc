/* Retail engine tr_model translation unit (0x117410..0x118520), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define RENDERER_MODEL_REGISTER_C_PIECE 2
#include "client/engine/renderer/renderer_model_register.c"
#undef RENDERER_MODEL_REGISTER_C_PIECE
#define RENDERER_MODEL_BOUNDS_C_PIECE 1
#include "client/engine/renderer/renderer_model_bounds.c"
#undef RENDERER_MODEL_BOUNDS_C_PIECE
#define RENDERER_MODEL_LOAD_C_PIECE 2
#include "client/engine/renderer/renderer_model_load.c"
#undef RENDERER_MODEL_LOAD_C_PIECE
#include "client/engine/renderer/renderer_model_texcoords.c"
#include "client/engine/renderer/renderer_model_optimize.c"
#define RENDERER_MODEL_REGISTER_C_PIECE 3
#include "client/engine/renderer/renderer_model_register.c"
#undef RENDERER_MODEL_REGISTER_C_PIECE
#include "client/engine/renderer/renderer_registration.c"
#define RENDERER_MODEL_REGISTER_C_PIECE 4
#include "client/engine/renderer/renderer_model_register.c"
#undef RENDERER_MODEL_REGISTER_C_PIECE
#define RENDERER_MODEL_BOUNDS_C_PIECE 2
#include "client/engine/renderer/renderer_model_bounds.c"
#undef RENDERER_MODEL_BOUNDS_C_PIECE
#include "client/engine/renderer/renderer_model_refresh.c"
#include "client/engine/renderer/renderer_static_model_cells.c"
