/* Retail engine tr_cmds translation unit (0x0efcc0..0x0f0c40), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define RENDERER_FRAME_COMMANDS_C_PIECE 1
#include "client/engine/renderer/renderer_frame_commands.c"
#undef RENDERER_FRAME_COMMANDS_C_PIECE
#define RENDERER_DRAW_SURFS_C_PIECE 4
#include "client/engine/renderer/renderer_draw_surfs.c"
#undef RENDERER_DRAW_SURFS_C_PIECE
#define RENDERER_FRAME_COMMANDS_C_PIECE 2
#include "client/engine/renderer/renderer_frame_commands.c"
#undef RENDERER_FRAME_COMMANDS_C_PIECE
#include "client/engine/renderer/renderer_pick_shader.c"
