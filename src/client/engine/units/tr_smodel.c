/* Retail engine tr_smodel translation unit (0x118520..0x11be90), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "client/engine/renderer/renderer_static_model_optimize.c"
#include "client/engine/renderer/renderer_static_model_build.c"
#define RENDERER_STATIC_MODEL_REGISTER_C_PIECE 1
#include "client/engine/renderer/renderer_static_model_register.c"
#undef RENDERER_STATIC_MODEL_REGISTER_C_PIECE
#include "client/engine/renderer/renderer_static_model_draw.c"
#include "client/engine/renderer/backend_static_model.c"
#define RENDERER_STATIC_MODEL_REGISTER_C_PIECE 2
#include "client/engine/renderer/renderer_static_model_register.c"
#undef RENDERER_STATIC_MODEL_REGISTER_C_PIECE
