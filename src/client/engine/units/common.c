/* Retail engine common translation unit (0x039880..0x03d860), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "qcommon/com_redirect.c"
#include "client/engine/com_print.c"
#define COM_LIFECYCLE_C_PIECE 1
#include "qcommon/com_lifecycle.c"
#undef COM_LIFECYCLE_C_PIECE
#define COM_ERROR_C_PIECE 1
#include "client/engine/com_error.c"
#undef COM_ERROR_C_PIECE
#include "qcommon/com_memory.c"
#define COM_ERROR_C_PIECE 2
#include "client/engine/com_error.c"
#undef COM_ERROR_C_PIECE
#define COM_COMMAND_HANDLERS_C_PIECE 1
#include "qcommon/com_command_handlers.c"
#undef COM_COMMAND_HANDLERS_C_PIECE
#define COM_STARTUP_COMMANDS_C_PIECE 1
#include "qcommon/com_startup_commands.c"
#undef COM_STARTUP_COMMANDS_C_PIECE
#define Q_SHARED_ENGINE_C_PIECE 3
#include "client/engine/q_shared_engine.c"
#undef Q_SHARED_ENGINE_C_PIECE
#define COM_STARTUP_COMMANDS_C_PIECE 2
#include "qcommon/com_startup_commands.c"
#undef COM_STARTUP_COMMANDS_C_PIECE
#include "qcommon/com_event_queue.c"
#include "qcommon/com_event_loop.c"
#define COM_COMMAND_HANDLERS_C_PIECE 2
#include "qcommon/com_command_handlers.c"
#undef COM_COMMAND_HANDLERS_C_PIECE
#include "client/engine/filesystem/filesystem_cdkey.c"
#define COM_STARTUP_C_PIECE 2
#include "client/engine/com_startup.c"
#undef COM_STARTUP_C_PIECE
#include "qcommon/com_config.c"
#include "qcommon/com_frame.c"
#include "client/engine/com_frame.c"
#define COM_LIFECYCLE_C_PIECE 2
#include "qcommon/com_lifecycle.c"
#undef COM_LIFECYCLE_C_PIECE
#include "client/engine/field_completion.c"
#include "animation/dobj_pool.c"
#define COM_ERROR_C_PIECE 3
#include "client/engine/com_error.c"
#undef COM_ERROR_C_PIECE
#define HUNK_ALLOC_C_PIECE 3
#include "qcommon/hunk_alloc.c"
#undef HUNK_ALLOC_C_PIECE
#define XANIM_TREE_C_PIECE 1
#include "animation/xanim_tree.c"
#undef XANIM_TREE_C_PIECE
#include "client/engine/com_weapon_memory.c"
#define Q_CVAR_C_PIECE 1
#include "qcommon/q_cvar.c"
#undef Q_CVAR_C_PIECE
#define SURFACE_TYPES_C_PIECE 2
#include "client/engine/surface_types.c"
#undef SURFACE_TYPES_C_PIECE
#include "qcommon/com_string.c"
#include "client/engine/com_globals.c"
