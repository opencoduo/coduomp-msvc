/* Retail engine cl_main translation unit (0x00f910..0x0173f0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define CLIENT_LIFECYCLE_C_PIECE 1
#include "client/engine/client/client_lifecycle.c"
#undef CLIENT_LIFECYCLE_C_PIECE
#include "client/engine/client/reliable_commands.c"
#define DEMO_RECORDING_C_PIECE 1
#include "client/engine/client/demo_recording.c"
#undef DEMO_RECORDING_C_PIECE
#define CLIENT_LIFECYCLE_C_PIECE 2
#include "client/engine/client/client_lifecycle.c"
#undef CLIENT_LIFECYCLE_C_PIECE
#define DOWNLOAD_PROTOCOL_C_PIECE 1
#include "client/engine/client/download_protocol.c"
#undef DOWNLOAD_PROTOCOL_C_PIECE
#define CLIENT_LIFECYCLE_C_PIECE 3
#include "client/engine/client/client_lifecycle.c"
#undef CLIENT_LIFECYCLE_C_PIECE
#define SERVER_BROWSER_C_PIECE 1
#include "client/engine/client/server_browser.c"
#undef SERVER_BROWSER_C_PIECE
#define CONNECTIONLESS_C_PIECE 1
#include "client/engine/client/connectionless.c"
#undef CONNECTIONLESS_C_PIECE
#define CGAME_FRAME_C_PIECE 5
#include "client/engine/client/cgame_frame.c"
#undef CGAME_FRAME_C_PIECE
#define DOWNLOAD_PROTOCOL_C_PIECE 2
#include "client/engine/client/download_protocol.c"
#undef DOWNLOAD_PROTOCOL_C_PIECE
#define CGAME_FRAME_C_PIECE 6
#include "client/engine/client/cgame_frame.c"
#undef CGAME_FRAME_C_PIECE
#define CLIENT_LIFECYCLE_C_PIECE 4
#include "client/engine/client/client_lifecycle.c"
#undef CLIENT_LIFECYCLE_C_PIECE
#define CGAME_INIT_C_PIECE 4
#include "client/engine/client/cgame_init.c"
#undef CGAME_INIT_C_PIECE
#define CLIENT_LIFECYCLE_C_PIECE 5
#include "client/engine/client/client_lifecycle.c"
#undef CLIENT_LIFECYCLE_C_PIECE
#define CONNECTIONLESS_C_PIECE 2
#include "client/engine/client/connectionless.c"
#undef CONNECTIONLESS_C_PIECE
#define CGAME_FRAME_C_PIECE 7
#include "client/engine/client/cgame_frame.c"
#undef CGAME_FRAME_C_PIECE
#define CLIENT_LIFECYCLE_C_PIECE 6
#include "client/engine/client/client_lifecycle.c"
#undef CLIENT_LIFECYCLE_C_PIECE
#define SERVER_BROWSER_C_PIECE 2
#include "client/engine/client/server_browser.c"
#undef SERVER_BROWSER_C_PIECE
#define CONNECTIONLESS_C_PIECE 3
#include "client/engine/client/connectionless.c"
#undef CONNECTIONLESS_C_PIECE
#define SERVER_BROWSER_C_PIECE 3
#include "client/engine/client/server_browser.c"
#undef SERVER_BROWSER_C_PIECE
#define CLIENT_LIFECYCLE_C_PIECE 7
#include "client/engine/client/client_lifecycle.c"
#undef CLIENT_LIFECYCLE_C_PIECE
/* debug_lines.c is this file's tail (retail 0x017000..0x0173f0), not a unit of its own: Mac emits
 * CL_ShutdownDebugData..CL_AddDebugString directly before CL_SetupForNewServerMap (CodeWarrior reverse source order
 * of one file), and the single-module numbering fixes XModelPartsPrecache. */
#include "client/engine/client/debug_lines.c"
