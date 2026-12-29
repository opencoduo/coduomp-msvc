/* Retail engine win_qgl translation unit (0x0c9140..0x0e2dd0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define GL_DEBUG_STRINGS_C_PIECE 1
#include "client/engine/renderer/gl_debug_strings.c"
#undef GL_DEBUG_STRINGS_C_PIECE
#define GL_DEBUG_WRAPPERS_C_PIECE 1
#include "client/engine/renderer/gl_debug_wrappers.c"
#undef GL_DEBUG_WRAPPERS_C_PIECE
#define GL_DEBUG_STRINGS_C_PIECE 2
#include "client/engine/renderer/gl_debug_strings.c"
#undef GL_DEBUG_STRINGS_C_PIECE
#define GL_DEBUG_WRAPPERS_C_PIECE 2
#include "client/engine/renderer/gl_debug_wrappers.c"
#undef GL_DEBUG_WRAPPERS_C_PIECE
#define WGL_DEBUG_WRAPPERS_C_PIECE 1
#include "client/engine/renderer/wgl_debug_wrappers.c"
#undef WGL_DEBUG_WRAPPERS_C_PIECE
#include "client/engine/renderer/gl_error_wrappers.c"
#define WGL_DEBUG_WRAPPERS_C_PIECE 2
#include "client/engine/renderer/wgl_debug_wrappers.c"
#undef WGL_DEBUG_WRAPPERS_C_PIECE
#define QGL_DISPATCH_C_PIECE 1
#include "client/engine/renderer/qgl_dispatch.c"
#undef QGL_DISPATCH_C_PIECE
#include "client/engine/renderer/gl_profile.c"
#include "client/engine/renderer/gl_error_controller.c"
#include "client/engine/renderer/gl_logging_controller.c"
