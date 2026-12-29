/* Retail engine files_tail translation unit (0x03f3e0..0x0415c0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define FILESYSTEM_HOST_FILES_C_PIECE 3
#include "filesystem/filesystem_host_files.c"
#undef FILESYSTEM_HOST_FILES_C_PIECE
#define FILESYSTEM_OPEN_WRITE_C_PIECE 2
#include "filesystem/filesystem_open_write.c"
#undef FILESYSTEM_OPEN_WRITE_C_PIECE
#define FILESYSTEM_HOST_FILES_C_PIECE 4
#include "filesystem/filesystem_host_files.c"
#undef FILESYSTEM_HOST_FILES_C_PIECE
#define FILESYSTEM_COMPARE_C_PIECE 2
#include "filesystem/filesystem_compare.c"
#undef FILESYSTEM_COMPARE_C_PIECE
#define SYSTEM_PLATFORM_C_PIECE 1
#include "client/engine/system_platform.c"
#undef SYSTEM_PLATFORM_C_PIECE
#define FILESYSTEM_READ_C_PIECE 2
#include "filesystem/filesystem_read.c"
#undef FILESYSTEM_READ_C_PIECE
#define FILESYSTEM_PURE_C_PIECE 3
#include "filesystem/filesystem_pure.c"
#undef FILESYSTEM_PURE_C_PIECE
#define FILESYSTEM_LIST_C_PIECE 2
#include "filesystem/filesystem_list.c"
#undef FILESYSTEM_LIST_C_PIECE
#define FILESYSTEM_COMMANDS_C_PIECE 2
#include "filesystem/filesystem_commands.c"
#undef FILESYSTEM_COMMANDS_C_PIECE
#define FILESYSTEM_PURE_C_PIECE 4
#include "filesystem/filesystem_pure.c"
#undef FILESYSTEM_PURE_C_PIECE
#define FILESYSTEM_COMMANDS_C_PIECE 3
#include "filesystem/filesystem_commands.c"
#undef FILESYSTEM_COMMANDS_C_PIECE
#define FILESYSTEM_PURE_C_PIECE 5
#include "filesystem/filesystem_pure.c"
#undef FILESYSTEM_PURE_C_PIECE
