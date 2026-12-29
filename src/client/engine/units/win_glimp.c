/* Retail engine win_glimp translation unit (0x0f3c30..0x0f70f0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define PLATFORM_WGL_C_PIECE 1
#include "client/engine/renderer/platform_wgl.c"
#undef PLATFORM_WGL_C_PIECE
#define QGL_DISPATCH_C_PIECE 2
#include "client/engine/renderer/qgl_dispatch.c"
#undef QGL_DISPATCH_C_PIECE
#define PLATFORM_WGL_C_PIECE 2
#include "client/engine/renderer/platform_wgl.c"
#undef PLATFORM_WGL_C_PIECE
#define GL_DEBUG_WRAPPERS_C_PIECE 3
#include "client/engine/renderer/gl_debug_wrappers.c"
#undef GL_DEBUG_WRAPPERS_C_PIECE
