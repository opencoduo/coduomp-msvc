/* Retail engine cl_input translation unit (0x00b530..0x00d6d0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define KEY_INPUT_C_PIECE 1
#include "client/engine/client/key_input.c"
#undef KEY_INPUT_C_PIECE
#define CGAME_FRAME_C_PIECE 2
#include "client/engine/client/cgame_frame.c"
#undef CGAME_FRAME_C_PIECE
#define KEY_INPUT_C_PIECE 2
#include "client/engine/client/key_input.c"
#undef KEY_INPUT_C_PIECE
#define CGAME_FRAME_C_PIECE 3
#include "client/engine/client/cgame_frame.c"
#undef CGAME_FRAME_C_PIECE
#define KEY_INPUT_C_PIECE 3
#include "client/engine/client/key_input.c"
#undef KEY_INPUT_C_PIECE
#define CGAME_FRAME_C_PIECE 4
#include "client/engine/client/cgame_frame.c"
#undef CGAME_FRAME_C_PIECE
#define KEY_INPUT_C_PIECE 4
#include "client/engine/client/key_input.c"
#undef KEY_INPUT_C_PIECE
