/* Retail engine cl_scrn translation unit (0x0196d0..0x01a460), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define SCREEN_C_PIECE 1
#include "client/engine/client/screen.c"
#undef SCREEN_C_PIECE
#define DEMO_RECORDING_C_PIECE 2
#include "client/engine/client/demo_recording.c"
#undef DEMO_RECORDING_C_PIECE
#define SCREEN_C_PIECE 2
#include "client/engine/client/screen.c"
#undef SCREEN_C_PIECE
