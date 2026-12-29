/* Retail engine files translation unit (0x02c8a0..0x031020), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define FILESYSTEM_CATALOG_CORE_C_PIECE 1
#include "filesystem/filesystem_catalog_core.c"
#undef FILESYSTEM_CATALOG_CORE_C_PIECE
#define FILESYSTEM_PURE_C_PIECE 1
#include "filesystem/filesystem_pure.c"
#undef FILESYSTEM_PURE_C_PIECE
#define FILESYSTEM_READ_LIFECYCLE_C_PIECE 1
#include "filesystem/filesystem_read_lifecycle.c"
#undef FILESYSTEM_READ_LIFECYCLE_C_PIECE
#define FILESYSTEM_CATALOG_CORE_C_PIECE 2
#include "filesystem/filesystem_catalog_core.c"
#undef FILESYSTEM_CATALOG_CORE_C_PIECE
#include "filesystem/filesystem_lookup.c"
#define FILESYSTEM_HANDLES_C_PIECE 1
#include "filesystem/filesystem_handles.c"
#undef FILESYSTEM_HANDLES_C_PIECE
#define FILESYSTEM_PATH_ORDER_C_PIECE 1
#include "filesystem/filesystem_path_order.c"
#undef FILESYSTEM_PATH_ORDER_C_PIECE
#include "filesystem/filesystem_path_build.c"
#define FILESYSTEM_HOST_FILES_C_PIECE 1
#include "filesystem/filesystem_host_files.c"
#undef FILESYSTEM_HOST_FILES_C_PIECE
#define FILESYSTEM_HANDLES_C_PIECE 2
#include "filesystem/filesystem_handles.c"
#undef FILESYSTEM_HANDLES_C_PIECE
#define FILESYSTEM_OPEN_WRITE_C_PIECE 1
#include "filesystem/filesystem_open_write.c"
#undef FILESYSTEM_OPEN_WRITE_C_PIECE
#define FILESYSTEM_COMPARE_C_PIECE 1
#include "filesystem/filesystem_compare.c"
#undef FILESYSTEM_COMPARE_C_PIECE
#include "filesystem/filesystem_open_read.c"
#define FILESYSTEM_OPEN_WRAPPERS_C_PIECE 1
#include "filesystem/filesystem_open_wrappers.c"
#undef FILESYSTEM_OPEN_WRAPPERS_C_PIECE
#include "filesystem/filesystem_short_path.c"
#define FILESYSTEM_HOST_FILES_C_PIECE 2
#include "filesystem/filesystem_host_files.c"
#undef FILESYSTEM_HOST_FILES_C_PIECE
#define FILESYSTEM_READ_C_PIECE 1
#include "filesystem/filesystem_read.c"
#undef FILESYSTEM_READ_C_PIECE
#define FILESYSTEM_WRITE_C_PIECE 1
#include "filesystem/filesystem_write.c"
#undef FILESYSTEM_WRITE_C_PIECE
#include "filesystem/filesystem_seek.c"
#include "filesystem/filesystem_read_file.c"
#define FILESYSTEM_READ_LIFECYCLE_C_PIECE 2
#include "filesystem/filesystem_read_lifecycle.c"
#undef FILESYSTEM_READ_LIFECYCLE_C_PIECE
#define FILESYSTEM_WRITE_C_PIECE 2
#include "filesystem/filesystem_write.c"
#undef FILESYSTEM_WRITE_C_PIECE
#include "filesystem/filesystem_pack.c"
#define FILESYSTEM_CATALOG_CORE_C_PIECE 3
#include "filesystem/filesystem_catalog_core.c"
#undef FILESYSTEM_CATALOG_CORE_C_PIECE
#define FILESYSTEM_LIST_C_PIECE 1
#include "filesystem/filesystem_list.c"
#undef FILESYSTEM_LIST_C_PIECE
#define FILESYSTEM_PATH_ORDER_C_PIECE 2
#include "filesystem/filesystem_path_order.c"
#undef FILESYSTEM_PATH_ORDER_C_PIECE
#define FILESYSTEM_COMMANDS_C_PIECE 1
#include "filesystem/filesystem_commands.c"
#undef FILESYSTEM_COMMANDS_C_PIECE
#define FILESYSTEM_PATH_ORDER_C_PIECE 3
#include "filesystem/filesystem_path_order.c"
#undef FILESYSTEM_PATH_ORDER_C_PIECE
#define FILESYSTEM_CATALOG_CORE_C_PIECE 4
#include "filesystem/filesystem_catalog_core.c"
#undef FILESYSTEM_CATALOG_CORE_C_PIECE
#include "filesystem/filesystem_searchpaths.c"
#include "filesystem/filesystem_loose_files.c"
#define FILESYSTEM_CATALOG_CORE_C_PIECE 5
#include "filesystem/filesystem_catalog_core.c"
#undef FILESYSTEM_CATALOG_CORE_C_PIECE
#define FILESYSTEM_SHUTDOWN_C_PIECE 1
#include "filesystem/filesystem_shutdown.c"
#undef FILESYSTEM_SHUTDOWN_C_PIECE
#define FILESYSTEM_CATALOG_CORE_C_PIECE 6
#include "filesystem/filesystem_catalog_core.c"
#undef FILESYSTEM_CATALOG_CORE_C_PIECE
#define FILESYSTEM_SHUTDOWN_C_PIECE 2
#include "filesystem/filesystem_shutdown.c"
#undef FILESYSTEM_SHUTDOWN_C_PIECE
#define FILESYSTEM_STARTUP_C_PIECE 1
#include "filesystem/filesystem_startup.c"
#undef FILESYSTEM_STARTUP_C_PIECE
#define FILESYSTEM_PURE_C_PIECE 2
#include "filesystem/filesystem_pure.c"
#undef FILESYSTEM_PURE_C_PIECE
#define FILESYSTEM_STARTUP_C_PIECE 2
#include "filesystem/filesystem_startup.c"
#undef FILESYSTEM_STARTUP_C_PIECE
#define FILESYSTEM_OPEN_WRAPPERS_C_PIECE 2
#include "filesystem/filesystem_open_wrappers.c"
#undef FILESYSTEM_OPEN_WRAPPERS_C_PIECE
#define FILESYSTEM_HANDLES_C_PIECE 3
#include "filesystem/filesystem_handles.c"
#undef FILESYSTEM_HANDLES_C_PIECE
#include "client/engine/filesystem/filesystem_globals.c"
