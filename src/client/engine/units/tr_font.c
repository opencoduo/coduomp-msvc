/* Retail engine tr_font translation unit (0x0e8850..0x0e9f70), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define RENDERER_FONT_C_PIECE 1
#include "client/engine/renderer/renderer_font.c"
#undef RENDERER_FONT_C_PIECE
#include "client/engine/renderer/renderer_freetype.c"
#define RENDERER_FONT_C_PIECE 2
#include "client/engine/renderer/renderer_font.c"
#undef RENDERER_FONT_C_PIECE
#include "client/engine/renderer/renderer_text.c"
